#include <catch2/catch_test_macros.hpp>
#include "config/ModConfig.hpp"

using namespace NightUI;

TEST_CASE("ModConfig: parse minimal YAML", "[config]") {
    std::string yaml = R"(
mod: "TestMod"
entryPage: "main"
pages: "ui/pages/"
)";
    auto config = ModConfig::Parse(yaml);
    REQUIRE(config.mod == "TestMod");
    REQUIRE(config.entryPage == "main");
    REQUIRE(config.pagesDir == "ui/pages/");
}

TEST_CASE("ModConfig: parse with inject", "[config]") {
    std::string yaml = R"(
mod: "OutfitSwitcher"
entryPage: "main"
pages: "ui/pages/"
components: "ui/components/"
styles: "ui/styles/"
inject:
  type: "hotkey"
)";
    auto config = ModConfig::Parse(yaml);
    REQUIRE(config.mod == "OutfitSwitcher");
    REQUIRE(config.componentsDir == "ui/components/");
    REQUIRE(config.stylesDir == "ui/styles/");
    REQUIRE(config.injectType == "hotkey");
}

TEST_CASE("ModConfig: missing required field", "[config]") {
    std::string yaml = R"(
entryPage: "main"
)";
    auto config = ModConfig::Parse(yaml);
    REQUIRE(config.mod.empty()); // no mod name = invalid
}
