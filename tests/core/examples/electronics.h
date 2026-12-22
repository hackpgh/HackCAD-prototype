// The module electronics (src/core/electronics/commands.cpp): a half breadboard, which makes the netlist, a resistor and an LED, a
// net, a pin added to it, a connection, and the LED deleted.
#pragma once

#include "example.h"

namespace examples {

inline Set electronics() {
    return {"electronics",
            {{"add_layout", R"({"type":"breadboard-half"})"},
             {"add_electronic_part", R"({"library":"resistor","prefix":"R","value":"220 Ω","pins":[{"number":"1"},{"number":"2"}]})"},
             {"add_electronic_part", R"({"library":"led-red","prefix":"D","value":"red","pins":[{"number":"1","name":"anode"},)"
                                     R"({"number":"2","name":"cathode"}],"ratings":{"forward_voltage":2.0,"forward_current":0.02}})"},
             {"add_net", R"({"name":"LED_A","role":"signal","pins":["R1.2"]})"},
             {"add_to_net", R"({"net":"net-1","pin":"D1.1"})"},
             {"connect_pins", R"({"from":"R1.1","to":"D1.2"})"},
             {"delete_electronic_part", R"({"part":"D1"})"}}};
}

} // namespace examples
