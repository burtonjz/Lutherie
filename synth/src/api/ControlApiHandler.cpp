/*
 * Copyright (C) 2025 Jared Burton
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU Lesser General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public License
 * along with this program. If not, see <https://www.gnu.org/licenses/>.
 */

#include "api/ControlApiHandler.hpp"

#include "capabilities/Parameters.hpp"
#include "config/Config.hpp"

#include "core/Engine.hpp"
#include "core/AudioEngine.hpp"
#include "core/MidiEngine.hpp"
#include "core/NodeManager.hpp"
#include "core/ConnectionManager.hpp"

#include "meta/ComponentRegistry.hpp"

#include "requests/CollectionRequest.hpp"
#include "requests/ConnectionRequest.hpp"

#include "status/ConnectionStatus.hpp"
#include "status/ParamStatus.hpp"

#include <netinet/in.h>
#include <spdlog/spdlog.h>
#include <sys/socket.h>

ControlApiHandler* ControlApiHandler::instance(){
    static ControlApiHandler* s_instance = nullptr ;
    if ( !s_instance ){
        s_instance = new ControlApiHandler();
    }
    return s_instance ;
}

ControlApiHandler::ControlApiHandler(){
    // register api handler functions
    registerHandler("get_audio_devices",       &ControlApiHandler::getAudioDevices);
    registerHandler("activate_audio_device",   &ControlApiHandler::activateAudioDevice);
    registerHandler("get_audio_device",        &ControlApiHandler::getAudioDevice);
    registerHandler("get_midi_devices",        &ControlApiHandler::getMidiDevices);
    registerHandler("set_midi_device",         &ControlApiHandler::setMidiDevice);
    registerHandler("set_state",               &ControlApiHandler::setState);
    registerHandler("get_configuration",       &ControlApiHandler::getConfiguration);
    registerHandler("load_patch",              &ControlApiHandler::loadPatch);
    registerHandler("add_component",           &ControlApiHandler::addComponent);
    registerHandler("remove_component",        &ControlApiHandler::removeComponent);
    registerHandler("create_connection",       &ControlApiHandler::handleConnectionRequest);
    registerHandler("remove_connection",       &ControlApiHandler::handleConnectionRequest);
    registerHandler("create_depth_connection", &ControlApiHandler::handleConnectionRequest);
    registerHandler("remove_depth_connection", &ControlApiHandler::handleConnectionRequest);
    registerHandler("sync_component",          &ControlApiHandler::syncComponent);
    registerHandler("get_parameter",           &ControlApiHandler::getParameter);
    registerHandler("set_parameter",           &ControlApiHandler::setParameter);
    registerHandler("get_parameter_default",   &ControlApiHandler::getParameterDefault);
    registerHandler("set_parameter_default",   &ControlApiHandler::setParameterDefault);
    registerHandler("get_parameter_range",     &ControlApiHandler::getParameterLimits);
    registerHandler("set_parameter_range",     &ControlApiHandler::setParameterLimits);
    registerHandler("reset_parameter",         &ControlApiHandler::resetParameter);
    registerHandler("add_collection_value",    &ControlApiHandler::parseCollectionRequest);
    registerHandler("remove_collection_value", &ControlApiHandler::parseCollectionRequest);
    registerHandler("get_collection_value",    &ControlApiHandler::parseCollectionRequest);
    registerHandler("get_collection_values",   &ControlApiHandler::parseCollectionRequest);
    registerHandler("set_collection_value",    &ControlApiHandler::parseCollectionRequest);
    registerHandler("reset_collection",        &ControlApiHandler::parseCollectionRequest);
    registerHandler("get_collection_range",    &ControlApiHandler::parseCollectionRequest);
    registerHandler("set_collection_range",    &ControlApiHandler::parseCollectionRequest);
    registerHandler("get_modulation_strategy", &ControlApiHandler::getModulationStrategy);
    registerHandler("set_modulation_strategy", &ControlApiHandler::setModulationStrategy);
    registerHandler("get_modulation_depth",    &ControlApiHandler::getModulationDepth);
    registerHandler("set_modulation_depth",    &ControlApiHandler::setModulationDepth);
    registerHandler("get_file_path",           &ControlApiHandler::getFilePath);
    registerHandler("set_file_path",           &ControlApiHandler::setFilePath);
    registerHandler("save_buffer",             &ControlApiHandler::saveBuffer);
    registerHandler("get_buffer_data",         &ControlApiHandler::getBufferData);
    registerHandler("midi_learn",              &ControlApiHandler::midiLearn);
    registerHandler("get_midi_control",        &ControlApiHandler::getMidiControl);
    registerHandler("set_midi_control",        &ControlApiHandler::setMidiControl);
}

void ControlApiHandler::start(){
    int serverPort = Config::get<int>("server.control_port").value() ;

    // Create socket
    int serverSock = socket(AF_INET, SOCK_STREAM, 0);
    if ( serverSock == -1 ){
        SPDLOG_WARN("Socket creation failed");
        exit(1);
    }
    int opt = 1 ;
    if ( setsockopt(serverSock, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) < 0 ){
        SPDLOG_WARN("setsockopt(SO_REUSEADDR) failed");
        exit(1);
    }

    // set socket as nonblocking
    fcntl(serverSock, F_SETFL, O_NONBLOCK);

    sockaddr_in serverAddr ;
    serverAddr.sin_family = AF_INET ;
    serverAddr.sin_addr.s_addr = INADDR_ANY ;
    serverAddr.sin_port = htons(serverPort);

    // Bind socket to address
    if ( bind(serverSock, (struct sockaddr*)&serverAddr, sizeof(serverAddr)) < 0 ){
        SPDLOG_WARN("Bind failed");
        exit(1);
    }

    // Listen for incoming connections
    if (listen(serverSock, 3) < 0){
        SPDLOG_WARN("Listen failed");
        return ;
    }

    SPDLOG_INFO("Control API running on port {}... ",serverPort);

    // Accept incoming client connections in a loop
    while ( !Engine::stop_flag ){
        int sock = accept(serverSock, nullptr, nullptr);
        if ( sock >= 0 ){
            // set client socket to non-blocking
            int flags = fcntl(sock, F_GETFL, 0);
            if ( flags == -1 ){
                perror("fcntl F_GETFL");
                close(sock);
                continue ;
            }
            if ( fcntl(sock, F_SETFL, flags | O_NONBLOCK ) == -1 ){
                perror("fcntl F_SETFL");
                close(sock);
                continue ;
            }

            // Handle client in a separate thread
            std::thread([sock](){
                ControlApiHandler::instance()->onClientConnection(sock);
            }).detach();  
        } else {
            // no pending connection; sleep briefly to avoid busy-wait
            std::this_thread::sleep_for(std::chrono::milliseconds(1000));
        }
    }

    // Close the server socket
    close(serverSock);
}

void ControlApiHandler::onClientConnection(int sock){
    char buffer[1024] = {0};
    std::string partialData ;
    clientSockets_.insert(sock);

    while ( !Engine::stop_flag ){
        ssize_t bytesReceived = recv(sock, buffer, sizeof(buffer) - 1, 0);
        if ( bytesReceived > 0 ){
            buffer[bytesReceived] = '\0' ; // null-terminate the buffer so it can be read into a string
            partialData += buffer ; // read buffered text into data string

            // loop until we find a newline character
            size_t pos ;
            while ( (pos = partialData.find('\n')) != std::string::npos ){
                // copy a complete message to our string to parse, then erase that portion from our data string.
                std::string jsonStr = partialData.substr(0,pos); 
                partialData.erase(0, pos + 1); 

                // handle the parsed json string
                handleClientMessage(jsonStr);
            }
        } else if ( bytesReceived == 0 ){
            break ;
        } else {
            if ( errno == EAGAIN || errno == EWOULDBLOCK ){
                std::this_thread::sleep_for(std::chrono::milliseconds(50));
                continue ;
            } else {
                perror("recv");
                break ;
            }
        }
    }

    clientSockets_.erase(sock);
    close(sock);
}

json ControlApiHandler::sendApiResponse(json& response, const std::string& err){
    if ( !response.contains("status") ){
        if ( err == "" ){
            response["status"] = "success" ;
        } else {
            response["status"] = "failed" ;
            response["error"] = err ;
            SPDLOG_ERROR("Api Request Failed: {}", err);
        }    
    }

    std::string r = response.dump() + '\n' ;
    SPDLOG_INFO("sending API response: {}", r.c_str());
    for ( const auto& sock : clientSockets_ ){
        send(sock, r.c_str(), r.size(), 0);
    }
    return response ;
}


void ControlApiHandler::handleClientMessage(const std::string& jsonStr){
    json request ;
    std::string action ;

    SPDLOG_INFO("received request: {}", jsonStr);

    try {
        request = json::parse(jsonStr);
        action = request["action"];
    } catch (const std::exception& e){
        sendApiResponse(request, "Error parsing json request: " + std::string(e.what()));
        return ;
    }
    
    auto handler = handlers_.find(action);
    if ( handler == handlers_.end() ){
        sendApiResponse(request, "unknown action requested: " + action );
        return ;
    }
    
    json response ;
    try {
        response = handler->second(request);
    } catch (const std::exception& e){
        sendApiResponse(request, std::string(e.what()));
        return ;
    }

    sendApiResponse(response);
}

const std::unordered_set<int>& ControlApiHandler::getOpenClientSockets() const {
    return clientSockets_ ;
}

json ControlApiHandler::getAudioDevices(const json& request){
    json response = request ;
    response["data"] = AudioEngine::instance()->availableDevices();

    return response ;
}

json ControlApiHandler::getMidiDevices(const json& request){
    json response = request ;
    response["data"] = MidiEngine::instance()->availableDevices();
    return response ;
}

json ControlApiHandler::activateAudioDevice(const json& request){
    json response = request ;
    
    int deviceId = response.at("device_id");
    bool preferred = response.at("preferred");
    
    AudioDevice* dev = AudioEngine::instance()->activateDevice(deviceId, preferred);
    if ( !dev ) throw std::invalid_argument("failed to set audio device");
        
    response["data"] = *dev ;
}

json ControlApiHandler::getAudioDevice(const json& request){
    json response = request ;

    NodeContext ctx ;
    try {
        ctx = response["node"];
    } catch(std::exception& e){
        throw std::invalid_argument("Cannot get audio device: did not provide node context.");
    }

    AudioDevice* dev = NodeManager::instance()->asType<AudioDevice>(ctx);
    if ( !dev ) throw std::invalid_argument("Cannot get audio device: node did not map to valid device.");

    response["data"] = *dev ;
    
    return response ;
}

json ControlApiHandler::setMidiDevice(const json& request){
    json response = request ;
    
    int deviceId = response.at("device_id");
    bool preferred = response.at("preferred");

    if ( MidiEngine::instance()->selectDevice(deviceId, preferred) ){
        return response ;
    } else {
        throw std::runtime_error("failed to set MIDI device");
    }
}

json ControlApiHandler::setState(const json& request){
    json response = request ;
    std::string state ;

    state = response.at("state");
    
    if ( state == "run" ){
        Engine::instance()->run();
        return response ;
    }

    if ( state == "stop" ){
        Engine::instance()->stop();
        return response ;
    }

    throw std::invalid_argument("Unrecognized engine state requested: " + state);
}

json ControlApiHandler::getConfiguration(const json& request){
    json response = request ;
    response["data"] = Engine::instance()->serialize();
    return response ;
}

json ControlApiHandler::loadPatch(const json& request){
    json response = request ;
    
    // create components
    if ( 
        !response.contains("components") ||
        !response.at("components").is_array() 
    ){
        throw std::invalid_argument("components array not properly defined");
    }

    IdMap idMap ; // old id, new id
    if ( ! loadCreateComponent(response["components"], idMap) ){
        throw std::runtime_error("Error creating components when loading patch");
    }

    loadUpdateIds(response, idMap);

    // connect components
    if ( response.contains("connections") ){
        if ( !loadConnectComponent(response.at("connections")) ){
            throw std::runtime_error("Error connecting components when loading patch");
        }
    }

    // reconnect midi controls
    if ( response.contains("midi_controls") ){
        if ( ! loadMidiControls(response.at("midi_controls")) ){
            throw std::runtime_error("Error configuring midi controls when loading patch");
        }
    }
    
    return response ;
}

json ControlApiHandler::addComponent(const json& request){
    json response = request ;
    ComponentType type ;
    std::string name ;

    name = response.at("name");
    type = ComponentRegistry::getComponentDescriptor(name).type ;

    response["node"] = NodeManager::instance()->createComponent(type);
    return response ;
}

json ControlApiHandler::removeComponent(const json& request){
    json response = request ;
    NodeContext ctx = response["node"];
    
    if ( NodeManager::instance()->removeComponent(ctx) ){
        return response ;
    }
    
    throw std::runtime_error("Could not remove component.");
}

json ControlApiHandler::syncComponent(const json& request){
    json response = request ;

    int componentId = response.at("componentId");
    
    auto c = NodeManager::instance()->getRaw(componentId);
    if ( !c ){
        throw std::invalid_argument(fmt::format("could not find component with id {}", componentId));
    }

    response["data"] = NodeManager::instance()->serializeComponent(c);
    return response ;
}

json ControlApiHandler::handleConnectionRequest(const json& request){
    json response = request ;
    
    ConnectionRequest req = [&] {
        try {
            return response.get<ConnectionRequest>();
        } catch (const std::exception& e){
            throw std::invalid_argument(fmt::format(
                "could not parse connection request: {}",
                e.what()
            ));
        }
    }();

    ConnectionStatus st = ConnectionManager::instance()->handleRequest(std::move(req));

    if ( st == ConnectionStatus::Ok ) return response ;
    if ( st == ConnectionStatus::Ignore ){
        SPDLOG_WARN("Connection request appears to be valid, but was ignored by connection manager.");
        return response ;
    }

    throw std::runtime_error(fmt::format(
        "Connection request was not successfully processed. Error Code: {}",
        st
    ));
}

json ControlApiHandler::getParameter(const json& request){
    json response = request ;
    NodeContext ctx = response.at("node");
    ParameterType p = response.at("parameter");

    auto* params = NodeManager::instance()->asCapability<Capability::Parameters>(ctx);
    if ( !params ) throw std::invalid_argument("could not find parameters with specified node context");
    
    auto v = params->currentValue(p);
    if ( !v ) throw std::runtime_error("could not retrieve parameter value.");

    response["value"] = v.value();
    return response ;
}

json ControlApiHandler::setParameter(const json& request){
    json response = request ;
    NodeContext ctx = response.at("node");
    ParameterType p = response.at("parameter");

    auto* params = NodeManager::instance()->asCapability<Capability::Parameters>(ctx);
    if ( !params ) throw std::invalid_argument("could not find parameters with specified node context");

    ParamStatus st = params->setCurrentValue(p, response.at("value"));
    if ( st == ParamStatus::Ok ) return response ;

    throw std::runtime_error(fmt::format("Could not set parameter value: error code: {}.", st));
}

json ControlApiHandler::getParameterDefault(const json& request){
    json response = request ;
    NodeContext ctx = response.at("node");
    ParameterType p = response.at("parameter");
    
    auto* params = NodeManager::instance()->asCapability<Capability::Parameters>(ctx);
    if ( !params ) throw std::invalid_argument("could not find parameters with specified node context");

    auto v = params->defaultValue(p);
    if ( !v ) throw std::runtime_error("could not retrieve parameter default.");

    response["value"] = v.value();
    return response ;
}

json ControlApiHandler::setParameterDefault(const json& request){
    json response = request ;
    NodeContext ctx = response.at("node");
    ParameterType p = response.at("parameter");

    auto* params = NodeManager::instance()->asCapability<Capability::Parameters>(ctx);
    if ( !params ) throw std::invalid_argument("could not find parameters with specified node context");

    ParamStatus st = params->setDefaultValue(p, response.at("value"));
    if ( st == ParamStatus::Ok ) return response ;

    throw std::runtime_error(fmt::format("Could not set parameter default: error code: {}.", st));
}

json ControlApiHandler::getParameterLimits(const json& request){
    json response = request ;
    NodeContext ctx = response.at("node");
    ParameterType p = response.at("parameter");

    auto* params = NodeManager::instance()->asCapability<Capability::Parameters>(ctx);
    if ( !params ) throw std::invalid_argument("could not find parameters with specified node context");

    auto lim = params->limits(p);
    if ( !lim ) throw std::runtime_error("could not retrieve parameter limits.");

    response["limits"] = lim.value() ;
    return response ;
}

json ControlApiHandler::setParameterLimits(const json& request){
    json response = request ;
    NodeContext ctx = response.at("node");
    ParameterType p = response.at("parameter");
    ParameterLimits lim = response.at("limits");

    auto* params = NodeManager::instance()->asCapability<Capability::Parameters>(ctx);
    if ( !params ) throw std::invalid_argument("could not find parameters with specified node context");

    ParamStatus st = params->setLimits(p, lim);
    if ( st == ParamStatus::Ok ) return response ;

    throw std::runtime_error(fmt::format("Could not set parameter limits: error code: {}.", st));
}

json ControlApiHandler::resetParameter(const json& request){
    json response = request ;
    NodeContext ctx = response.at("node");
    ParameterType p = response.at("parameter");

    auto* params = NodeManager::instance()->asCapability<Capability::Parameters>(ctx);
    if ( !params ) throw std::invalid_argument("could not find parameters with specified node context");

    ParamStatus st = params->resetValue(p);
    if ( st == ParamStatus::Ok ) return response ;

    throw std::runtime_error(fmt::format("Could not reset parameter: error code: {}.", st));
}

json ControlApiHandler::parseCollectionRequest(const json& request){
    json response = request ;
    CollectionRequest req = response ;

    auto* params = NodeManager::instance()->asCapability<Capability::Parameters>(req.node());
    if ( !params ) throw std::invalid_argument("could not find parameters with specified node context");

    const CollectionDescriptor& cd = req.descriptor();
    
    switch(req.action()){
    case CollectionAction::ADD:       
        size_t idx = params->addCollectionValue(cd, *req.value());
    case CollectionAction::REMOVE:    
        return params->removeCollectionValue(cd, *req.index());
    case CollectionAction::GET:       return params->getCollectionValue(c, cd, req);
    case CollectionAction::GET_ALL:   return params->getCollectionValues(c, cd, req);
    case CollectionAction::SET:       return params->setCollectionValue(c, cd, req);
    case CollectionAction::ADD_ALL:   return params->addCollectionValues(c, cd, req);
    case CollectionAction::RESET:     return params->resetCollection(c, cd, req);
    default:                          
        throw std::invalid_argument("Unexpected Collection Action received");
    }
}

json ControlApiHandler::addCollectionValue(Parameters* params, const CollectionDescriptor& cd, CollectionRequest& request){
    ParameterMap* params = c->getParameters();
    try {
        json response = request ;

        switch ( cd.structure ){
        case CollectionStructure::Independent:
            request.index = params->addCollectionValueDispatch(cd.params[0], request.value);
            params->getCollection(cd.params[0])->notifyListeners();
            break ;
        case CollectionStructure::Grouped:
            for ( size_t i = 0 ; i < cd.groupSize ; ++i ){
                size_t idx = c->getParameters()->addCollectionValueDispatch(cd.params[0], (*request.value)[i]);
                if ( i == 0 ) request.index = idx ;
            }
            params->getCollection(cd.params[0])->notifyListeners();
            break ;
        case CollectionStructure::Synchronized:
            for ( size_t i = 0 ; i < cd.params.size() ; ++i ){
                request.index = c->getParameters()->addCollectionValueDispatch(
                    cd.params[i], 
                    (*request.value)[GET_PARAMETER_TRAIT_MEMBER(cd.params[i], name)]
                );
                params->getCollection(cd.params[i])->notifyListeners();
            }
            break ;
        default: 
            throw std::invalid_argument("unrecognized collection structure");
        }
    } catch (const std::exception& e){
        throw std::runtime_error(fmt::format(
            "failed to add collection value: {}",
            e.what()
        ));
    }

    return request ;
}

json ControlApiHandler::removeCollectionValue(Parameters* params, const CollectionDescriptor& cd, const CollectionRequest& request){
    ParameterMap* params = c->getParameters();
    try {
        switch ( cd.structure ){
        case CollectionStructure::Independent:
            params->removeCollectionValueDispatch(cd.params[0], *request.index);
            params->getCollection(cd.params[0])->notifyListeners();
            break ;
        case CollectionStructure::Grouped:
            for ( size_t i = 0 ; i < cd.groupSize ; ++i ){
                params->removeCollectionValueDispatch(cd.params[0], *request.index);
            }
            params->getCollection(cd.params[0])->notifyListeners();
            break ;
        case CollectionStructure::Synchronized:
            for ( size_t i = 0 ; i < cd.params.size() ; ++i ){
                params->removeCollectionValueDispatch(cd.params[i], *request.index);
                params->getCollection(cd.params[i])->notifyListeners();
            }
            break ;
        default: 
            throw std::invalid_argument("unrecognized collection structure");
        }
    } catch (const std::exception& e){
        throw std::runtime_error(fmt::format(
            "failed to remove collection value: {}",
            e.what()
        ));
    }

    return request ;
}

json ControlApiHandler::getCollectionValue(Parameters* params, const CollectionDescriptor& cd, CollectionRequest& request){
    ParameterMap* params = c->getParameters();
    try {
        switch ( cd.structure ){
        case CollectionStructure::Independent:
            request.value = params->getCollectionValueDispatch(cd.params[0], *request.index);
            break ;
        case CollectionStructure::Grouped:
            for ( size_t i = 0 ; i < cd.groupSize ; ++i ){
                (*request.value)[i] = params->getCollectionValueDispatch(cd.params[0], *request.index);
            }
            break ;
        case CollectionStructure::Synchronized:
            request.value = json::object();
            for ( size_t i = 0 ; i < cd.params.size() ; ++i ){
                (*request.value)[GET_PARAMETER_TRAIT_MEMBER(cd.params[i], name)] = 
                    params->getCollectionValueDispatch(cd.params[i], *request.index);
            }
            break ;
        default: 
            throw std::invalid_argument("unrecognized collection structure");
        }
    } catch (const std::exception& e){
        throw std::runtime_error(fmt::format(
            "failed to get collection value: {}",
            e.what()
        ));
    }

    return request ;
}

json ControlApiHandler::getCollectionValues(Parameters* params, const CollectionDescriptor& cd, CollectionRequest& request){
    ParameterMap* params = c->getParameters();
    try {
        switch ( cd.structure ){
        case CollectionStructure::Independent:
        case CollectionStructure::Grouped:
            request.value = params->getCollectionValuesDispatch(cd.params[0]);
            break ;
        case CollectionStructure::Synchronized:
            request.value = json::object();
            for ( size_t i = 0 ; i < cd.params.size() ; ++i ){
                (*request.value)[GET_PARAMETER_TRAIT_MEMBER(cd.params[i], name)] = 
                    params->getCollectionValuesDispatch(cd.params[i]);
            }
            break ;
        default: 
            throw std::invalid_argument("unrecognized collection structure");
        }
    } catch (const std::exception& e){
        throw std::runtime_error(fmt::format(
            "failed to get collection values: {}",
            e.what()
        ));
    }

    return request ;
}


json ControlApiHandler::setCollectionValue(Parameters* params, const CollectionDescriptor& cd, const CollectionRequest& request){
    ParameterMap* params = c->getParameters();
    try {
        switch ( cd.structure ){
        case CollectionStructure::Independent:
            params->setCollectionValueDispatch(cd.params[0], *request.index, *request.value);
            params->getCollection(cd.params[0])->notifyListeners();
            break ;
        case CollectionStructure::Grouped:
            for ( size_t i = 0 ; i < cd.groupSize ; ++i ){
                params->setCollectionValueDispatch(cd.params[0], *request.index + i, (*request.value)[i]);
            }
            params->getCollection(cd.params[0])->notifyListeners();
            break ;
        case CollectionStructure::Synchronized:
            for ( size_t i = 0 ; i < cd.params.size() ; ++i ){
                params->setCollectionValueDispatch(cd.params[i], *request.index, 
                    (*request.value)[GET_PARAMETER_TRAIT_MEMBER(cd.params[i], name)]);
                params->getCollection(cd.params[i])->notifyListeners();
            }
            break ;
        default: 
            throw std::invalid_argument("unrecognized collection structure");
        }
    } catch (const std::exception& e){
        throw std::runtime_error(fmt::format(
            "failed to set collection value: {}",
            e.what()
        ));
    }

    json response = request ;
    return response ;
}


json ControlApiHandler::addCollectionValues(Parameters* params, const CollectionDescriptor& cd, const CollectionRequest& request){
    ParameterMap* params = c->getParameters();
    try {
        switch ( cd.structure ){
        case CollectionStructure::Independent:
            params->addCollectionValuesDispatch(cd.params[0], *request.value);
            params->getCollection(cd.params[0])->notifyListeners();
            break ;
        case CollectionStructure::Grouped:
            for ( size_t i = 0 ; i < cd.groupSize ; ++i ){
                params->addCollectionValuesDispatch(cd.params[0], (*request.value)[i]);
            }
            params->getCollection(cd.params[0])->notifyListeners();
            break ;
        case CollectionStructure::Synchronized:
            for ( size_t i = 0 ; i < cd.params.size() ; ++i ){
                params->addCollectionValuesDispatch(cd.params[i],
                    (*request.value)[GET_PARAMETER_TRAIT_MEMBER(cd.params[i], name)]);
                params->getCollection(cd.params[i])->notifyListeners();
            }
            break ;
        default: 
            throw std::invalid_argument("unrecognized collection structure");
        }
    } catch (const std::exception& e){
        throw std::runtime_error(fmt::format(
            "failed to set collection values: {}",
            e.what()
        ));
    }

    json response = request ;
    return response ;
}

json ControlApiHandler::resetCollection(Parameters* params, const CollectionDescriptor& cd, const CollectionRequest& request){
    ParameterMap* params = c->getParameters();
    try {
        switch ( cd.structure ){
        case CollectionStructure::Independent:
            params->resetCollectionDispatch(cd.params[0]);
            params->getCollection(cd.params[0])->notifyListeners();
            break ;
        case CollectionStructure::Grouped:
            for ( size_t i = 0 ; i < cd.groupSize ; ++i ){
                params->resetCollectionDispatch(cd.params[0]);
            }
            params->getCollection(cd.params[0])->notifyListeners();
            break ;
        case CollectionStructure::Synchronized:
            for ( size_t i = 0 ; i < cd.params.size() ; ++i ){
                params->resetCollectionDispatch(cd.params[i]);
                params->getCollection(cd.params[i])->notifyListeners();
            }
            break ;
        default: 
            throw std::invalid_argument("unrecognized collection structure");
        }
    } catch (const std::exception& e){
        throw std::runtime_error(fmt::format(
            "failed to set collection value: {}",
            e.what()
        ));
    }

    return request ;
}

json ControlApiHandler::getModulationStrategy(const json& request){
    int id = request.at("componentId");
    ParameterType p = stringToParameter(request.at("parameter"));
    json response = request ;

    auto component = NodeManager::instance()->getRaw(id);
    if (!component){
        throw std::invalid_argument(fmt::format(
            "Could not find component with id = {}",
            id
        ));
    }

    auto descriptor = ComponentRegistry::getComponentDescriptor(component->getType());
    const auto& modulatable = descriptor.modulatableParameters ;
    auto it = std::find(modulatable.begin(), modulatable.end(), p);
    if ( it == modulatable.end() ){
        throw std::invalid_argument(fmt::format(
            "Parameter {} is not modulatable for component named {}.",
            std::string(GET_PARAMETER_TRAIT_MEMBER(p, name)),
            descriptor.name
        ));
    }
    
    response["strategy"] = component->getParameterModulationStrategy(p);
    return response ;
}

json ControlApiHandler::setModulationStrategy(const json& request){
    int id = request.at("componentId");
    ParameterType p = stringToParameter(request.at("parameter"));
    ModulationStrategy s = static_cast<ModulationStrategy>(request.at("strategy"));
    json response = request ;

    auto component = NodeManager::instance()->getRaw(id);
    if (!component){
        throw std::invalid_argument(fmt::format(
            "Could not find component with id = {}",
            id
        ));
    }

    auto descriptor = ComponentRegistry::getComponentDescriptor(component->getType());
    const auto& modulatable = descriptor.modulatableParameters ;
    auto it = std::find(modulatable.begin(), modulatable.end(), p);
    if ( it == modulatable.end() ){
        throw std::invalid_argument(fmt::format(
            "Parameter {} is not modulatable for component named {}.",
            std::string(GET_PARAMETER_TRAIT_MEMBER(p, name)),
            descriptor.name
        ));
    }

    component->setParameterModulationStrategy(p, s);
    return response ;
}

json ControlApiHandler::getModulationDepth(const json& request){
    int id = request.at("componentId");
    ParameterType p = stringToParameter(request.at("parameter"));

    auto component = NodeManager::instance()->getRaw(id);
    if ( !component ){
        throw std::invalid_argument(fmt::format(
            "Could not find component with id = {}",
            id
        ));
    }
    
    auto descriptor = ComponentRegistry::getComponentDescriptor(component->getType());
    const auto& modulatable = descriptor.modulatableParameters ;
    auto it = std::find(modulatable.begin(), modulatable.end(), p);
    if ( it == modulatable.end() ){
        throw std::invalid_argument(fmt::format(
            "Parameter {} is not modulatable for component named {}.",
            std::string(GET_PARAMETER_TRAIT_MEMBER(p, name)),
            descriptor.name
        ));
    }

    json response = request ;
    response["depth"] = component->getParameterDepth(p);
    return response ;
}


json ControlApiHandler::setModulationDepth(const json& request){
    int id = request.at("componentId");
    ParameterType p = stringToParameter(request.at("parameter"));
    double depth = request.at("depth");
    json response = request ;

    auto component = NodeManager::instance()->getRaw(id);
    if (!component){
        throw std::invalid_argument(fmt::format("Could not find component with id = {}", id));
    }
    
    auto descriptor = ComponentRegistry::getComponentDescriptor(component->getType());
    const auto& modulatable = descriptor.modulatableParameters ;
    auto it = std::find(modulatable.begin(), modulatable.end(), p);
    if ( it == modulatable.end() ){
        throw std::invalid_argument(fmt::format(
            "Parameter {} is not modulatable for component named {}.",
            std::string(GET_PARAMETER_TRAIT_MEMBER(p, name)),
            descriptor.name
        ));
    }

    component->setParameterDepth(p, depth);
    return response ;
}

json ControlApiHandler::getFilePath(const json& request){
    json response = request ;
    NodeContext ctx = response.at("node");

    FileComponent* c = NodeManager::instance()->getFileComponent(id);
    if ( !c ){
        throw std::invalid_argument(fmt::format(
            "File component with id {} not found",
            id
        ));
    }

    response["path"] = c->path();

    return response ;
}

json ControlApiHandler::setFilePath(const json& request){
    json response = request ;
    NodeContext ctx = response.at("node");
    std::string path = response.at("path");

    FileComponent* c = NodeManager::instance()->getFileComponent(id);
    if ( !c ){
        throw std::invalid_argument(fmt::format(
            "File component with id {} not found",
            id
        ));
    }

    c->setPath(path);
    return response ;
}

json ControlApiHandler::saveBuffer(const json& request){
    json response = request ;
    NodeContext ctx = response.at("node");
    std::string path = response.at("path");

    BufferIO* c = NodeManager::instance()->getBufferComponent(id);
    if ( !c ){
        throw std::invalid_argument(fmt::format(
            "Buffer component with id {} not found",
            id
        ));
    }

    c->saveBuffer(path);
    return response ;
}

json ControlApiHandler::getBufferData(const json& request){
    json response = request ;
    int id = request.at("componentId");
    size_t channel = response.at("channel");


    BufferIO* c = NodeManager::instance()->getBufferComponent(id);
    if ( !c ){
        throw std::invalid_argument(fmt::format(
            "Buffer component with id {} not found",
            id
        ));
    }

    if ( channel >= c->numOutputs() ){
        throw std::invalid_argument(fmt::format(
            "Invalid channel number for buffer component. Got {}, but only has {} channels",
            channel, c->numOutputs()
        ));
    }

    const auto& buffer = c->getBuffer(channel);
    DataApiHeader header {
        .componentId = static_cast<uint32_t>(id),
        .channel = static_cast<uint32_t>(channel),
    };

    DataApiHandler::instance()->sendApiData(header, buffer.data(), buffer.size());
    return response ;

}

json ControlApiHandler::midiLearn(const json& request){
    // this is a special case. if we don't have a value/control type,
    // then we need to tell the control router to start a learn session
    // otherwise, we just pass through the response from the control router
    // which calls the api directly
    if ( request.contains("value") && request.contains("control_type") ){
        return request ;    
    }

    MidiControlRouter::instance()->setLearning(true);
    json response = request ;
    response["status"] = "pending" ;
    return response ;
}

json ControlApiHandler::getMidiControl(const json& request){
    int id = request.at("componentId");
    ParameterType p = stringToParameter(request.at("parameter"));

    Parameters* params = NodeManager::instance()->getRaw(id);
    if ( !c ){
        throw std::invalid_argument(fmt::format(
            "Component with id {} not found",
            id
        ));
    }

    uint8_t ctrl = MidiControlRouter::instance()->getControlForRoute(c, p);

    if ( ctrl == MidiControlRouter::INVALID_ROUTE ){
        throw std::invalid_argument(fmt::format(
            "no midi control route specified for component with"
            "id {} on {}",
            id, GET_PARAMETER_TRAIT_MEMBER(p, name)
        ));
    }

    json response = request ;
    response["value"] = ctrl ;

    return response ;
}

json ControlApiHandler::setMidiControl(const json& request){
    int id = request.at("componentId");
    ParameterType p = stringToParameter(request.at("parameter"));
    uint8_t ctrl = request.at("value");

    Parameters* params = NodeManager::instance()->getRaw(id);
    if ( !c ){
        throw std::invalid_argument(fmt::format(
            "Component with id {} not found",
            id
        ));
    }

    if ( ctrl > 127 ){
        throw std::invalid_argument(fmt::format(
            "midi control identifier {} is not valid",
            ctrl
        ));
    }

    auto router = MidiControlRouter::instance();
    if ( request.contains("control_type") ){
        MidiControlRouter::ControlType ctrlType ;
        try {
             ctrlType = MidiControlRouter::stringToControlType(request.at("control_type"));
        } catch ( std::exception& e){
            throw std::invalid_argument(fmt::format(
                "cannot process set midi request, control type is invalid: {}", 
                request.at("control_type").dump()
            ));
        }
        router->setMidiControlType(ctrl, ctrlType);
    }

    
    router->registerRoute(ctrl, c, p);

    return request ;
}

bool ControlApiHandler::loadCreateComponent(const json& components, IdMap& idMap){
    json params ;
    int id ;
    json componentRequest ;
    json componentResponse ;

    bool success = true ;
    for ( const auto& component : components ){
        try {
            id = component.at("id");
            componentRequest["action"] = "add_component" ;
            componentRequest["name"] = component.at("name") ;
            componentResponse = addComponent(componentRequest);
            sendApiResponse(componentResponse);
            idMap[id] = componentResponse["componentId"];

            if ( component.contains("parameters") ){
                success = success && loadCreateComponentSetParameters(idMap.at(id), component.at("parameters"));
            }

            if ( component.contains("collection") ){
                success = success && loadCreateComponentSetCollection(idMap.at(id), component.at("collection"));
            }
        } catch ( const std::exception& e ){
            SPDLOG_WARN("Error creating component: {}", std::string(e.what()));
            success = false ;
        }
    }

    return success ;
}

bool ControlApiHandler::loadCreateComponentSetParameters(int id, const json& params){
    bool success = true ;
    try {
        for ( const auto& [p, data] : params.items() ){
            if ( data.contains("currentValue") ){
                json parameterRequest ;
                parameterRequest["action"] = "set_component_parameter" ;
                parameterRequest["componentId"] = id ;
                parameterRequest["parameter"] = p ;
                parameterRequest["value"] = data.at("currentValue") ;
                auto parameterResponse = setParameter(parameterRequest);
                sendApiResponse(parameterResponse);
                success = success && parameterResponse.at("status") == "success" ;
            }

            if ( data.contains("minimumValue") && data.contains("maximumValue") ){
                json rangeRequest ;
                rangeRequest["action"] = "set_parameter_range" ;
                rangeRequest["componentId"] = id ;
                rangeRequest["parameter"] = p ;
                rangeRequest["minimum"] = data.at("minimumValue");
                rangeRequest["maximum"] = data.at("maximumValue");
                auto rangeResponse = setParameterLimits(rangeRequest);
                sendApiResponse(rangeResponse);
                success = success && rangeResponse.at("status") == "success" ;
            }
        }
    } catch (const std::exception& e){
        SPDLOG_ERROR(e.what());
        return false ;
    }
    
    return success ;
}

bool ControlApiHandler::loadCreateComponentSetCollection(int id, const json& collection){
    auto c = NodeManager::instance()->getRaw(id);
    if ( !c ){
        SPDLOG_ERROR("cannot process collection request for a component that doesn't exist");
        return false ;
    }

    ComponentDescriptor descriptor = ComponentRegistry::getComponentDescriptor(c->getType());
    if ( !descriptor.hasCollection() ){
        SPDLOG_ERROR("cannot process collection request for a component that shouldn't have a collection");
        return false ;
    }

    CollectionRequest req ;
    try {
        req = collection ;
    } catch (const std::exception& e){
        SPDLOG_ERROR(
            "Could not parse parameter collection object {}. Error: {}",
            collection.dump(), e.what()
        );
        return false ;
    }
    
    req.componentId = id ;
    req.action = CollectionAction::ADD_ALL ;
    auto resp = addCollectionValues(c,descriptor.collectionDescriptor(),req);
    sendApiResponse(resp);

    return true ;
}

bool ControlApiHandler::loadConnectComponent(const json& connections){
    if ( connections.empty() ) return true ;
    if ( !connections.is_array() ) return false ;

    bool success = true ;
    for ( auto c : connections ){         
        json connectionResponse = handleConnectionRequest(c);
        sendApiResponse(connectionResponse);
        if ( ! connectionResponse.contains("status") || connectionResponse.at("status") != "success" ){
            SPDLOG_ERROR("error requesting connection: {}", connectionResponse.dump());
            success = false ;
        }
    }
    return success ;
}

bool ControlApiHandler::loadMidiControls(const json& controls){
    if ( controls.empty() ) return true ;
    if ( !controls.is_array() ) return false ;

    bool success = true ;
    for ( auto c : controls ){
        try {
            auto response = setMidiControl(c);
            sendApiResponse(response);
        } catch (std::exception& e){
            SPDLOG_ERROR("error loading midi control: {}", e.what());
            success = false ;
        }
    }

    return success ;
}

void ControlApiHandler::loadUpdateIds(json& j, const std::unordered_map<int, int>& idMap){
    if ( j.is_object() ){
        // Update known ID fields in objects
        std::vector<std::string> idKeys = {"id", "int", "componentId", "modulatorId"};
        for ( const auto& key : idKeys ){
            if ( j.contains(key) && j[key].is_number_integer() ){
                int currentId = j[key];
                auto it = idMap.find(currentId);
                if ( it != idMap.end() ){
                    j[key] = it->second; 
                }
            }
        }
        
        // Handle known arrays that contain bare IDs
        std::vector<std::string> idArrayKeys = {"MidiHandlers", "midiListeners", "MidiListeners", "componentIds"};
        for ( const auto& key : idArrayKeys ){
            if ( j.contains(key) && j[key].is_array() ){
                for (auto& element : j[key]){
                    if (element.is_number_integer()){
                        int currentId = element;
                        auto it = idMap.find(currentId);
                        if (it != idMap.end()){
                            element = it->second;
                        }
                    }
                }
            }
        }
        
        // Recurse into all values
        for ( auto& [key, value] : j.items() ){
            loadUpdateIds(value, idMap);
        }
    }
    else if ( j.is_array() ){
        // Recurse into array elements
        for (auto& element : j){
            loadUpdateIds(element, idMap);
        }
    }
}

const CollectionDescriptor& ControlApiHandler::getCollectionDescriptor(ComponentType t) const {
    const ComponentDescriptor& descriptor = ComponentRegistry::getComponentDescriptor(t);
    int idx = descriptor.hasCollection();
    if ( idx == -1 ){
        std::string msg = fmt::format(
            "Cannot retrieve collection from Component Type {}.",  
            ComponentRegistry::getComponentDescriptor(t).name
        );
        SPDLOG_ERROR(msg);
        throw std::invalid_argument(msg);
    }

    return descriptor.collectionDescriptor();
}