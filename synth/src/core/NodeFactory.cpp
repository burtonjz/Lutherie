#include "core/NodeFactory.hpp"

int NodeFactory::createFromJson(ComponentType type, const json& j ){
    switch(type){
        #define X(NAME) \
            case ComponentType::NAME: return NodeManager::instance()->createComponent<ComponentType::NAME>();
            COMPONENT_TYPE_LIST
        #undef X
    default: 
        throw std::runtime_error("invalid component requested.");
    }
}