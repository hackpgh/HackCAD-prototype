// The register of the messages that the core sends instead of sentences (R-APP-027 C2, TC-2).
#include "core/json.h"
#include "core/messages.h"
#include "hackcad/hc_api.h"

#include <gtest/gtest.h>

#include <algorithm>
#include <set>
#include <string>
#include <string_view>

// Every registered ID has an English text, for one and for several, that names the values it shows.
TEST(messages, every_id_has_english) {
    std::set<std::string_view> ids;
    for (const auto &message : messages::all()) {
        EXPECT_TRUE(ids.insert(message.id).second) << message.id << " is registered twice";
        EXPECT_FALSE(message.one.empty()) << message.id;
        EXPECT_FALSE(message.other.empty()) << message.id;
        EXPECT_NE(message.other.find("{count}"), std::string_view::npos) << message.id << " has a form for several, so a count";
    }
    EXPECT_TRUE(ids.contains("bodies exported"));
}

// hc_messages() gives the register to the shell, the source of every translation.
TEST(messages, the_register_is_given_as_json) {
    const auto text = json::parse(hc_messages());
    ASSERT_TRUE(text);
    const auto &list = *text->member("messages")->as<json::Array>();
    ASSERT_EQ(list.size(), messages::all().size());
    const auto exported = std::find_if(list.begin(), list.end(), [](const json::Value &one) { return *one.member("id")->as<std::string>() == "bodies exported"; });
    ASSERT_NE(exported, list.end());
    EXPECT_EQ(*exported->member("one")->as<std::string>(), "Exported {count} body");
    EXPECT_EQ(*exported->member("other")->as<std::string>(), "Exported {count} bodies");
}
