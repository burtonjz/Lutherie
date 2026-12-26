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

#ifndef MIDI_HANDLER_HPP_
#define MIDI_HANDLER_HPP_

#include "capabilities/Capability.hpp"
#include "capabilities/IO.hpp"
#include "containers/Mask.hpp"
#include "midi/MidiNote.hpp"
#include "observe/MidiObserver.hpp"
#include "routing/ConnectionHandlerImpl.hpp"
#include "types/ConnectionType.hpp"
#include "types/SocketType.hpp"

// forward declarations
class MidiIO ; 
class MidiProcessor ;

template <> struct ConnectionTraits<MidiIO> {
    static constexpr bool inputEdge = false ;
    static constexpr bool outputEdge = true ; 
    static constexpr bool observer = true ; 
    static constexpr bool modulation = false ; 

    using TObserver = MidiObserver ;

    static constexpr std::array supportedTypes {
        ConnectionType::Midi
    };

    static constexpr std::array supportedSockets {
        SocketType::MidiInbound
    };
};

class MidiIO : 
    public Capability,
    public IO,
    public ConnectionHandlerImpl<MidiIO>
{
private:
    using NoteMap = std::array<MidiNote,128> ;

    MidiProcessor& processor_ ;

    std::vector<NoteMap> notes_ ; 
    std::vector<Mask<128>> active_ ;
    
    std::vector<uint8_t> lastNotePressed_ ;
    std::vector<uint8_t> lastNoteReleased_ ;
    
public:
    MidiIO(Node& parent, MidiProcessor& processor, size_t inputs, size_t outputs);
    ~MidiIO() = default ;
    
    void handleKeyPressed(MidiNote note, size_t ch = 0);
    void handleKeyReleased(MidiNote note, size_t ch = 0);
    void handlePitchbend(float pitchbend, size_t ch = 0);

    // determines if a note should be killed on tick. 
    // Default behavior is to kill a note as soon as note off is received via Midi
    virtual bool shouldKillNote(const MidiNote& anote) const ;
    
    void processEvents();
    void tick(float dt);

private:
    void reset();
    void setActive(uint8_t note, size_t ch = 0);
    void processEvent(MidiNote note, size_t ch = 0);

    friend MidiProcessor ; // just for view wrappers
    
};

template<>                                  
struct CapabilityTraits<Capability::MidiIO>{  
    using Type = MidiIO ;
};

#endif // MIDI_HANDLER_HPP_