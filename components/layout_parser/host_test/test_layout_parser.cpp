// Testy parsera na PC. Ten main() nigdy nie trafia na ESP32.
// W zlych testach zepsuta jest tylko jedna rzecz, zeby bylo wiadomo, co parser odrzucil.
#include "layout_parser.hpp"
#include "unity.h"
#include <array>
#include <cstdlib>
#include <string>

void setUp() {}
void tearDown() {}

// ---------- pomocnicy: tekst -> cJSON -> parser -> sprzatanie ----------
/**
 * Message:
 * 
 */


static bool parseSeparatorText(const char* text, SeparatorData& box)
{
    cJSON* json = cJSON_Parse(text);
    TEST_ASSERT_NOT_NULL_MESSAGE(json, "literowka w JSON-ie w tescie");
    const bool ok = parseSeparator(json, box);
    cJSON_Delete(json);
    return ok;
}

static bool parseTextText(const char* text, TextData& box)
{
    cJSON* json = cJSON_Parse(text);
    TEST_ASSERT_NOT_NULL_MESSAGE(json, "literowka w JSON-ie w tescie");
    const bool ok = parseText(json, box);
    cJSON_Delete(json);
    return ok;
}

static bool parseSystemText(const char* text, DisplayConf& conf)
{
    cJSON* json = cJSON_Parse(text);
    TEST_ASSERT_NOT_NULL_MESSAGE(json, "literowka w JSON-ie w tescie");
    const bool ok = parseSystemData(json, conf);
    cJSON_Delete(json);
    return ok;
}

// ---------- separator ----------

static void test_separator_reads_all_fields()
{
    SeparatorData box;
    TEST_ASSERT_TRUE(parseSeparatorText(
        R"({"id": "sep1", "x": 3, "y": 12, "width": 40, "height": 1, "color": [10, 20, 30]})", box));
    TEST_ASSERT_EQUAL_STRING("sep1", box.id);
    TEST_ASSERT_EQUAL_UINT8(3, box.x);
    TEST_ASSERT_EQUAL_UINT8(12, box.y);
    TEST_ASSERT_EQUAL_UINT8(40, box.width);
    TEST_ASSERT_EQUAL_UINT8(1, box.height);
    TEST_ASSERT_EQUAL_UINT8(10, box.color[0]);
    TEST_ASSERT_EQUAL_UINT8(20, box.color[1]);
    TEST_ASSERT_EQUAL_UINT8(30, box.color[2]);
}

static void test_separator_accepts_x_0_and_255()
{
    SeparatorData box;
    box.x = 7;
    TEST_ASSERT_TRUE(parseSeparatorText(
        R"({"id": "sep1", "x": 0, "y": 12, "width": 40, "height": 1, "color": [10, 20, 30]})", box));
    TEST_ASSERT_EQUAL_UINT8(0, box.x);
    TEST_ASSERT_TRUE(parseSeparatorText(
        R"({"id": "sep1", "x": 255, "y": 12, "width": 40, "height": 1, "color": [10, 20, 30]})", box));
    TEST_ASSERT_EQUAL_UINT8(255, box.x);
}

static void test_separator_rejects_x_out_of_range()
{
    SeparatorData box;
    TEST_ASSERT_FALSE(parseSeparatorText(
        R"({"id": "sep1", "x": 256, "y": 12, "width": 40, "height": 1, "color": [10, 20, 30]})", box));
    TEST_ASSERT_FALSE(parseSeparatorText(
        R"({"id": "sep1", "x": -1, "y": 12, "width": 40, "height": 1, "color": [10, 20, 30]})", box));
}

static void test_separator_rejects_missing_x()
{
    SeparatorData box;
    TEST_ASSERT_FALSE(parseSeparatorText(
        R"({"id": "sep1", "y": 12, "width": 40, "height": 1, "color": [10, 20, 30]})", box));
}

static void test_separator_rejects_x_as_text()
{
    SeparatorData box;
    TEST_ASSERT_FALSE(parseSeparatorText(
        R"({"id": "sep1", "x": "3", "y": 12, "width": 40, "height": 1, "color": [10, 20, 30]})", box));
}

static void test_separator_rejects_size_0()
{
    SeparatorData box;
    TEST_ASSERT_FALSE(parseSeparatorText(
        R"({"id": "sep1", "x": 3, "y": 12, "width": 0, "height": 1, "color": [10, 20, 30]})", box));
    TEST_ASSERT_FALSE(parseSeparatorText(
        R"({"id": "sep1", "x": 3, "y": 12, "width": 40, "height": 0, "color": [10, 20, 30]})", box));
}

static void test_separator_rejects_bad_color()
{
    SeparatorData box;
    // dwie liczby, cztery liczby, liczba za duza, nie tablica
    TEST_ASSERT_FALSE(parseSeparatorText(
        R"({"id": "sep1", "x": 3, "y": 12, "width": 40, "height": 1, "color": [10, 20]})", box));
    TEST_ASSERT_FALSE(parseSeparatorText(
        R"({"id": "sep1", "x": 3, "y": 12, "width": 40, "height": 1, "color": [10, 20, 30, 40]})", box));
    TEST_ASSERT_FALSE(parseSeparatorText(
        R"({"id": "sep1", "x": 3, "y": 12, "width": 40, "height": 1, "color": [10, 20, 256]})", box));
    TEST_ASSERT_FALSE(parseSeparatorText(
        R"({"id": "sep1", "x": 3, "y": 12, "width": 40, "height": 1, "color": "red"})", box));
}

static void test_separator_rejects_missing_id()
{
    SeparatorData box;
    TEST_ASSERT_FALSE(parseSeparatorText(
        R"({"x": 3, "y": 12, "width": 40, "height": 1, "color": [10, 20, 30]})", box));
}

static void test_separator_id_length_limit()
{
    SeparatorData box;
    // 31 znakow: miesci sie razem z '\0'
    TEST_ASSERT_TRUE(parseSeparatorText(
        R"({"id": "1234567890123456789012345678901", "x": 3, "y": 12, "width": 40, "height": 1, "color": [10, 20, 30]})", box));
    TEST_ASSERT_EQUAL_STRING("1234567890123456789012345678901", box.id);
    // 32 znaki: o jeden za duzo
    TEST_ASSERT_FALSE(parseSeparatorText(
        R"({"id": "12345678901234567890123456789012", "x": 3, "y": 12, "width": 40, "height": 1, "color": [10, 20, 30]})", box));
}

static void test_separator_keeps_old_data_on_error()
{
    SeparatorData box;
    box.x = 7;
    // zly jest dopiero ostatni element, wiec x i reszta zostaly juz przeczytane
    TEST_ASSERT_FALSE(parseSeparatorText(
        R"({"id": "sep1", "x": 3, "y": 12, "width": 40, "height": 1, "color": [10, 20, 300]})", box));
    TEST_ASSERT_EQUAL_UINT8(7, box.x);
    TEST_ASSERT_EQUAL_STRING("", box.id);
}

static void test_separator_rejects_non_object()
{
    SeparatorData box;
    TEST_ASSERT_FALSE(parseSeparatorText("[]", box));
    TEST_ASSERT_FALSE(parseSeparator(nullptr, box));
}

// ---------- dane systemowe ----------

static void test_system_reads_all_fields()
{
    DisplayConf conf;
    TEST_ASSERT_TRUE(parseSystemText(R"({"version": "v1.2.alpha", "xRes": 64, "yRes": 32})", conf));
    TEST_ASSERT_EQUAL_STRING("v1.2.alpha", conf.version);
    TEST_ASSERT_EQUAL_UINT16(64, conf.width);
    TEST_ASSERT_EQUAL_UINT16(32, conf.height);
}

static void test_system_accepts_res_above_255()
{
    DisplayConf conf;
    TEST_ASSERT_TRUE(parseSystemText(R"({"version": "v1", "xRes": 256, "yRes": 65535})", conf));
    TEST_ASSERT_EQUAL_UINT16(256, conf.width);
    TEST_ASSERT_EQUAL_UINT16(65535, conf.height);
}

static void test_system_rejects_missing_field()
{
    DisplayConf conf;
    TEST_ASSERT_FALSE(parseSystemText(R"({"xRes": 64, "yRes": 32})", conf));
    TEST_ASSERT_FALSE(parseSystemText(R"({"version": "v1", "yRes": 32})", conf));
    TEST_ASSERT_FALSE(parseSystemText(R"({"version": "v1", "xRes": 64})", conf));
}

static void test_system_rejects_xres_0()
{
    DisplayConf conf;
    TEST_ASSERT_FALSE(parseSystemText(R"({"version": "v1", "xRes": 0, "yRes": 32})", conf));
}

static void test_system_rejects_yres_0()
{
    DisplayConf conf;
    TEST_ASSERT_FALSE(parseSystemText(R"({"version": "v1", "xRes": 64, "yRes": 0})", conf));
}

static void test_system_rejects_res_out_of_range()
{
    DisplayConf conf;
    TEST_ASSERT_FALSE(parseSystemText(R"({"version": "v1", "xRes": 65536, "yRes": 32})", conf));
    TEST_ASSERT_FALSE(parseSystemText(R"({"version": "v1", "xRes": 64, "yRes": -1})", conf));
}

static void test_system_rejects_version_as_number()
{
    DisplayConf conf;
    TEST_ASSERT_FALSE(parseSystemText(R"({"version": 1, "xRes": 64, "yRes": 32})", conf));
}

static void test_system_version_length_limit()
{
    DisplayConf conf;
    // 15 znakow przechodzi, 16 juz nie (miejsce na '\0')
    TEST_ASSERT_TRUE(parseSystemText(R"({"version": "123456789012345", "xRes": 64, "yRes": 32})", conf));
    TEST_ASSERT_FALSE(parseSystemText(R"({"version": "1234567890123456", "xRes": 64, "yRes": 32})", conf));
}

static void test_system_keeps_old_data_on_error()
{
    DisplayConf conf;
    conf.width = 7;
    TEST_ASSERT_FALSE(parseSystemText(R"({"version": "v1", "xRes": 64, "yRes": 70000})", conf));
    TEST_ASSERT_EQUAL_UINT16(7, conf.width);
    TEST_ASSERT_EQUAL_STRING("", conf.version);
}

static void test_system_rejects_non_object()
{
    DisplayConf conf;
    TEST_ASSERT_FALSE(parseSystemText("[]", conf));
    TEST_ASSERT_FALSE(parseSystemData(nullptr, conf));
}

// ---------- uszkodzone i dziwne dane ----------
// Tu tekst moze w ogole nie byc JSON-em: cJSON_Parse zwraca wtedy nullptr i parser ma go odrzucic.

static const std::string goodSeparator =
    R"({"id": "sep1", "x": 3, "y": 12, "width": 40, "height": 1, "color": [10, 20, 30]})";
static const std::string goodSystem = R"({"version": "v1.2.alpha", "xRes": 64, "yRes": 32})";

static bool separatorFromRaw(const std::string& text, SeparatorData& box)
{
    cJSON* json = cJSON_Parse(text.c_str());
    const bool ok = parseSeparator(json, box);
    cJSON_Delete(json);
    return ok;
}

static bool systemFromRaw(const std::string& text, DisplayConf& conf)
{
    cJSON* json = cJSON_Parse(text.c_str());
    const bool ok = parseSystemData(json, conf);
    cJSON_Delete(json);
    return ok;
}

// Odrzucone przez oba parsery i stare dane nietkniete
static void assertBothReject(const std::string& text)
{
    SeparatorData box;
    box.x = 7;
    TEST_ASSERT_FALSE_MESSAGE(separatorFromRaw(text, box), text.c_str());
    TEST_ASSERT_EQUAL_UINT8_MESSAGE(7, box.x, text.c_str());

    DisplayConf conf;
    conf.width = 7;
    TEST_ASSERT_FALSE_MESSAGE(systemFromRaw(text, conf), text.c_str());
    TEST_ASSERT_EQUAL_UINT16_MESSAGE(7, conf.width, text.c_str());
}

static std::string replaced(std::string text, const std::string& from, const std::string& to)
{
    const size_t at = text.find(from);
    TEST_ASSERT_TRUE_MESSAGE(at != std::string::npos, from.c_str());
    return text.replace(at, from.size(), to);
}

static void test_edge_empty_input()
{
    for (const char* text : {"", " ", "\n\t  \r\n", "{}", "[]", "{ }"}) assertBothReject(text);
}

static void test_edge_json_but_not_object()
{
    for (const char* text : {"null", "true", "42", "\"tekst\"", "[1, 2, 3]", "[{}]"}) assertBothReject(text);
}

static void test_edge_unreadable_data()
{
    for (const char* text : {"\x01\x02\x03", "\xFF\xFE\xFA", "<html>404</html>", "kotek", "{\xFF\xFF}", "\x7F" "ELF"})
        assertBothReject(text);
}

static void test_edge_damaged_braces()
{
    for (const char* text : {"{", "}", "}{", "{{}}", "{]", "[}"}) assertBothReject(text);
    assertBothReject(goodSeparator.substr(1));   // bez pierwszego {
    assertBothReject(goodSystem.substr(1));
}

static void test_edge_damaged_syntax()
{
    SeparatorData box;
    TEST_ASSERT_FALSE(separatorFromRaw(replaced(goodSeparator, "\"x\": 3", "\"x\" 3"), box));       // brak :
    TEST_ASSERT_FALSE(separatorFromRaw(replaced(goodSeparator, "3, \"y\"", "3 \"y\""), box));       // brak ,
    TEST_ASSERT_FALSE(separatorFromRaw(replaced(goodSeparator, "\"sep1\"", "\"sep1"), box));        // brak "
    TEST_ASSERT_FALSE(separatorFromRaw(replaced(goodSeparator, "\"x\"", "x"), box));                // klucz bez ""
    TEST_ASSERT_FALSE(separatorFromRaw(replaced(goodSeparator, "\"x\"", "'x'"), box));              // zle cudzyslowy
    TEST_ASSERT_FALSE(separatorFromRaw(replaced(goodSeparator, "30]", "30"), box));                 // brak ]
    TEST_ASSERT_FALSE(separatorFromRaw(replaced(goodSeparator, "30]}", "30],}"), box));             // przecinek na koncu
}

// Jak wiadomosc MQTT urwana w polowie: kazda mozliwa dlugosc
static void test_edge_truncated_at_every_length()
{
    for (size_t length = 0; length < goodSeparator.size(); length++) assertBothReject(goodSeparator.substr(0, length));
    for (size_t length = 0; length < goodSystem.size(); length++) assertBothReject(goodSystem.substr(0, length));
}

// Kazdy bajt podmieniony na kazda wartosc: parser nie moze sie wysypac,
// a gdy odrzuca, nie moze ruszyc starych danych
static void test_edge_every_byte_corrupted()
{
    for (size_t i = 0; i < goodSeparator.size(); i++)
    {
        for (int value = 0; value < 256; value++)
        {
            std::string text = goodSeparator;
            text[i] = static_cast<char>(value);
            SeparatorData box;
            box.x = 77;
            if (separatorFromRaw(text, box)) TEST_ASSERT_TRUE_MESSAGE(box.width >= 1 && box.height >= 1, text.c_str());
            else TEST_ASSERT_EQUAL_UINT8_MESSAGE(77, box.x, text.c_str());
        }
    }
    for (size_t i = 0; i < goodSystem.size(); i++)
    {
        for (int value = 0; value < 256; value++)
        {
            std::string text = goodSystem;
            text[i] = static_cast<char>(value);
            DisplayConf conf;
            conf.width = 777;
            if (!systemFromRaw(text, conf)) TEST_ASSERT_EQUAL_UINT16_MESSAGE(777, conf.width, text.c_str());
        }
    }
}

static void test_edge_weird_keys_are_not_matched()
{
    SeparatorData box;
    for (const char* key : {"\"X\"", "\" x\"", "\"x \"", "\"\"", "\"x\\n\"", "\"\xC5\xBC\""})
        TEST_ASSERT_FALSE_MESSAGE(separatorFromRaw(replaced(goodSeparator, "\"x\"", key), box), key);

    DisplayConf conf;
    for (const char* key : {"\"xres\"", "\"XRES\"", "\"xRes \"", "\"\""})
        TEST_ASSERT_FALSE_MESSAGE(systemFromRaw(replaced(goodSystem, "\"xRes\"", key), conf), key);
}

static void test_edge_unknown_extra_keys_are_ignored()
{
    SeparatorData box;
    TEST_ASSERT_TRUE(separatorFromRaw(
        replaced(goodSeparator, "{", R"({"": 1, "🐱": null, "$%^ &*": {"x": 99}, "type": "separator", )"), box));
    TEST_ASSERT_EQUAL_UINT8(3, box.x);   // nie 99 z zagniezdzonego obiektu
}

static void test_edge_wrong_types()
{
    SeparatorData box;
    for (const char* bad : {"null", "true", "false", "\"3\"", "[]", "[3]", "{}"})
    {
        TEST_ASSERT_FALSE_MESSAGE(separatorFromRaw(replaced(goodSeparator, "\"x\": 3", std::string("\"x\": ") + bad), box), bad);
        TEST_ASSERT_FALSE_MESSAGE(separatorFromRaw(replaced(goodSeparator, "\"height\": 1", std::string("\"height\": ") + bad), box), bad);
    }
    for (const char* bad : {"null", "true", "5", "[]", "{}"})
        TEST_ASSERT_FALSE_MESSAGE(separatorFromRaw(replaced(goodSeparator, "\"sep1\"", bad), box), bad);
    for (const char* bad : {"null", "[]", "{}", "[[10], 20, 30]", "[\"10\", 20, 30]", "[null, 20, 30]", "[-1, 20, 30]"})
        TEST_ASSERT_FALSE_MESSAGE(separatorFromRaw(replaced(goodSeparator, "[10, 20, 30]", bad), box), bad);

    DisplayConf conf;
    for (const char* bad : {"null", "true", "\"64\"", "[64]", "{}"})
        TEST_ASSERT_FALSE_MESSAGE(systemFromRaw(replaced(goodSystem, "64", bad), conf), bad);
    for (const char* bad : {"null", "true", "1.2", "[]", "{}"})
        TEST_ASSERT_FALSE_MESSAGE(systemFromRaw(replaced(goodSystem, "\"v1.2.alpha\"", bad), conf), bad);
}

static void test_edge_huge_numbers()
{
    SeparatorData box;
    DisplayConf conf;
    for (const char* huge : {"4294967299", "99999999999999999999", "-99999999999999999999", "1e999", "-1e999"})
    {
        TEST_ASSERT_FALSE_MESSAGE(separatorFromRaw(replaced(goodSeparator, "\"x\": 3", std::string("\"x\": ") + huge), box), huge);
        TEST_ASSERT_FALSE_MESSAGE(systemFromRaw(replaced(goodSystem, "64", huge), conf), huge);
    }
}

static void test_edge_very_long_text()
{
    SeparatorData box;
    TEST_ASSERT_FALSE(separatorFromRaw(replaced(goodSeparator, "sep1", std::string(20000, 'a')), box));
    DisplayConf conf;
    TEST_ASSERT_FALSE(systemFromRaw(replaced(goodSystem, "v1.2.alpha", std::string(20000, 'a')), conf));
}

static void test_separator_rejects_empty_id()
{
    SeparatorData box;
    TEST_ASSERT_FALSE(parseSeparatorText(
        R"({"id": "", "x": 3, "y": 12, "width": 40, "height": 1, "color": [10, 20, 30]})", box));
}

// ====================== TEXT BOX TESTS ======================
static void test_text_normal()
{
    TextData box;
    TEST_ASSERT_TRUE(parseTextText(
        R"({"id":"title","x":4,"y":4,"width":60,"height":10,"color":[103,210,226],"text":"TURBO","font":"font5x7"})", box));
}

static void test_text_normal_polish()
{
    TextData box;
    TEST_ASSERT_TRUE(parseTextText(
        R"({"id":"pl","x":4,"y":48,"width":60,"height":8,"color":[166,179,203],"text":"zażółć","font":"font4x6"})", box));
}

static void test_text_empty(){
    TextData box;
    TEST_ASSERT_FALSE(parseTextText(
        R"({"id":"t","x":4,"y":4,"width":60,"height":10,"color":[1,2,3],"font":"font5x7"})", box));
}

static std::string textJson(const std::string& text, const std::string& font)
{
    return R"({"id":"title","x":4,"y":5,"width":60,"height":10,"color":[103,210,226],"text":")" + text +
           R"(","font":")" + font + R"("})";
}

static void test_text_reads_all_fields()
{
    TextData box;
    TEST_ASSERT_TRUE(parseTextText(textJson("TURBO", "font5x7").c_str(), box));
    TEST_ASSERT_EQUAL_STRING("title", box.id);
    TEST_ASSERT_EQUAL_UINT8(4, box.x);
    TEST_ASSERT_EQUAL_UINT8(5, box.y);
    TEST_ASSERT_EQUAL_UINT8(60, box.width);
    TEST_ASSERT_EQUAL_UINT8(10, box.height);
    TEST_ASSERT_EQUAL_UINT8(103, box.color[0]);
    TEST_ASSERT_EQUAL_UINT8(210, box.color[1]);
    TEST_ASSERT_EQUAL_UINT8(226, box.color[2]);
    TEST_ASSERT_EQUAL_STRING("TURBO", box.text);
    TEST_ASSERT_EQUAL_STRING("font5x7", box.font);
}

static void test_text_rejects_empty_text_or_font()
{
    TextData box;
    TEST_ASSERT_FALSE(parseTextText(textJson("", "font5x7").c_str(), box));
    TEST_ASSERT_FALSE(parseTextText(textJson("TURBO", "").c_str(), box));
}

static void test_text_rejects_missing_field()
{
    TextData box;
    // brak text
    TEST_ASSERT_FALSE(parseTextText(
        R"({"id":"t","x":4,"y":5,"width":60,"height":10,"color":[1,2,3],"font":"font5x7"})", box));
    // brak font
    TEST_ASSERT_FALSE(parseTextText(
        R"({"id":"t","x":4,"y":5,"width":60,"height":10,"color":[1,2,3],"text":"TURBO"})", box));
    // brak color
    TEST_ASSERT_FALSE(parseTextText(
        R"({"id":"t","x":4,"y":5,"width":60,"height":10,"text":"TURBO","font":"font5x7"})", box));
    // brak x (wspolna czesc, readBox)
    TEST_ASSERT_FALSE(parseTextText(
        R"({"id":"t","y":5,"width":60,"height":10,"color":[1,2,3],"text":"TURBO","font":"font5x7"})", box));
}

static void test_text_rejects_wrong_types()
{
    TextData box;
    // text jako liczba
    TEST_ASSERT_FALSE(parseTextText(
        R"({"id":"t","x":4,"y":5,"width":60,"height":10,"color":[1,2,3],"text":123,"font":"font5x7"})", box));
    // font jako liczba
    TEST_ASSERT_FALSE(parseTextText(
        R"({"id":"t","x":4,"y":5,"width":60,"height":10,"color":[1,2,3],"text":"TURBO","font":5})", box));
    // kolor ma tylko 2 liczby
    TEST_ASSERT_FALSE(parseTextText(
        R"({"id":"t","x":4,"y":5,"width":60,"height":10,"color":[1,2],"text":"TURBO","font":"font5x7"})", box));
}

static void test_text_length_limits()
{
    TextData box;
    // najdluzszy, ktory sie miesci: rozmiar bufora minus 1 na '\0'
    const std::string maxText(sizeof(box.text) - 1, 'a');
    const std::string maxFont(sizeof(box.font) - 1, 'f');

    TEST_ASSERT_TRUE(parseTextText(textJson(maxText, maxFont).c_str(), box));
    TEST_ASSERT_EQUAL_STRING(maxText.c_str(), box.text);
    TEST_ASSERT_EQUAL_STRING(maxFont.c_str(), box.font);

    // o jeden znak za duzo
    TEST_ASSERT_FALSE(parseTextText(textJson(maxText + "a", "font5x7").c_str(), box));
    TEST_ASSERT_FALSE(parseTextText(textJson("TURBO", maxFont + "f").c_str(), box));
}

static void test_text_keeps_old_data_on_error()
{
    TextData box;
    TEST_ASSERT_TRUE(parseTextText(textJson("TURBO", "font5x7").c_str(), box));
    // id, x i text sa dobre, dopiero font jest zly
    TEST_ASSERT_FALSE(parseTextText(
        R"({"id":"new","x":50,"y":5,"width":60,"height":10,"color":[1,2,3],"text":"NEW","font":""})", box));
    TEST_ASSERT_EQUAL_STRING("title", box.id);
    TEST_ASSERT_EQUAL_UINT8(4, box.x);
    TEST_ASSERT_EQUAL_UINT8(103, box.color[0]);
    TEST_ASSERT_EQUAL_STRING("TURBO", box.text);
    TEST_ASSERT_EQUAL_STRING("font5x7", box.font);
}

static void test_text_rejects_non_object()
{
    TextData box;
    TEST_ASSERT_FALSE(parseText(nullptr, box));
    TEST_ASSERT_FALSE(parseTextText("[1, 2, 3]", box));
}



// ---------- obrazek ----------

static bool parseImageText(const std::string& text, IconData& box)
{
    cJSON* json = cJSON_Parse(text.c_str());
    TEST_ASSERT_NOT_NULL_MESSAGE(json, "literowka w JSON-ie w tescie");
    const bool ok = parseImage(json, box);
    cJSON_Delete(json);
    return ok;
}

static std::string imageJson(int width, int height, const std::string& pixels)
{
    return R"({"id":"img","x":3,"y":4,"width":)" + std::to_string(width) +
           R"(,"height":)" + std::to_string(height) + R"(,"pixels":")" + pixels + R"("})";
}

static void assertPixel(const IconData& box, size_t index, uint8_t r, uint8_t g, uint8_t b)
{
    TEST_ASSERT_LESS_THAN(box.pixels.size(), index);
    TEST_ASSERT_EQUAL_UINT8(r, box.pixels[index][0]);
    TEST_ASSERT_EQUAL_UINT8(g, box.pixels[index][1]);
    TEST_ASSERT_EQUAL_UINT8(b, box.pixels[index][2]);
}

// ---------- zegar ----------

static bool parseClockText(const char* text, ClockData& box)
{
    cJSON* json = cJSON_Parse(text);
    const bool ok = parseClock(json, box);
    cJSON_Delete(json);
    return ok;
}

static void test_clock_reads_all_fields()
{
    ClockData box;
    TEST_ASSERT_TRUE(parseClockText(R"({"type":"clock","id":"b1","x":2,"y":3,"width":30,"height":12,"font":"font6x12","color":[1,2,3]})", box));
    TEST_ASSERT_EQUAL_STRING("b1", box.id);
    TEST_ASSERT_EQUAL_UINT8(30, box.width);
    TEST_ASSERT_EQUAL_STRING("font6x12", box.font);
    TEST_ASSERT_EQUAL_UINT8(3, box.color[2]);
    TEST_ASSERT_FALSE(parseClockText(R"({"id":"b1","x":2,"y":3,"width":30,"height":12,"color":[1,2,3]})", box));
    TEST_ASSERT_FALSE(parseClockText(R"({"id":"b1","x":2,"y":3,"width":30,"height":12,"font":"font6x12"})", box));
}

static void test_weather_reads_utc_offset()
{
    std::array<WeatherData, 1> data{{{"temperature_2m", "C", 0, "current", 0}}};
    std::optional<int> offset;
    TEST_ASSERT_TRUE(parseWeather(R"({"current":{"temperature_2m":5}})", data, &offset));
    TEST_ASSERT_FALSE(offset.has_value());
    TEST_ASSERT_TRUE(parseWeather(R"({"utc_offset_seconds":-3600,"current":{"temperature_2m":5}})", data, &offset));
    TEST_ASSERT_EQUAL_INT(-3600, offset.value_or(0));
    TEST_ASSERT_FALSE(parseWeather(R"({"error":true})", data, &offset));
    TEST_ASSERT_EQUAL_INT(-3600, offset.value_or(0));      // a wrong reply does not lose the time zone
}

// ---------- uklad z pliku ----------

static FILE* layoutFile(const std::string& text)
{
    FILE* file = std::tmpfile();
    TEST_ASSERT_NOT_NULL(file);
    std::fwrite(text.data(), 1, text.size(), file);
    return file;
}

// Caly uklad przez plik: pierwszy blok to obrazek
static bool imageFromFile(const std::string& block, IconData& box, std::string& text)
{
    FILE* file = layoutFile(R"({"blocks":[)" + block + "]}");
    bool ok = isLayout(file) && readLayoutText(file, text);
    cJSON* json = cJSON_Parse(text.c_str());
    ok = ok && parseImage(cJSON_GetArrayItem(cJSON_GetObjectItemCaseSensitive(json, "blocks"), 0), box, file);
    cJSON_Delete(json);
    std::fclose(file);
    return ok;
}

static void test_file_image_same_as_from_text()
{
    for (int side : {1, 2, 13, 48, 62, 64})
    {
        const char* colors[] = {"/wAA", "AP8A", "AAD/", "////", "ECAw"};
        std::string pixels;
        for (int i = 0; i < side * side; i++) pixels += colors[(i * 7 + i / side) % 5];
        IconData expected, box;
        std::string text;
        TEST_ASSERT_TRUE(parseImageText(imageJson(side, side, pixels), expected));
        TEST_ASSERT_TRUE(imageFromFile(imageJson(side, side, pixels), box, text));
        TEST_ASSERT_TRUE(expected.pixels == box.pixels);
        TEST_ASSERT_LESS_THAN(120, text.size());        // the picture is not in the text
    }
}

static void test_file_text_without_pictures_is_unchanged()
{
    const std::string json = R"({"blocks":[{"text":"\"pixels\":\"AAAA\"","a":"pixels","b":"x\\"},{"pixels2":"AAAA","pixel":"BBBB"}]})";
    FILE* file = layoutFile(json);
    std::string text;
    TEST_ASSERT_TRUE(readLayoutText(file, text));
    std::fclose(file);
    TEST_ASSERT_EQUAL_STRING(json.c_str(), text.c_str());
}

static void test_file_image_spaces_and_order()
{
    IconData box;
    std::string text;
    TEST_ASSERT_TRUE(imageFromFile(R"({ "pixels" : "/wAAAP8A" , "height":1, "width":2,"y":0,"x":0,"id":"img"})", box, text));
    TEST_ASSERT_EQUAL_size_t(2, box.pixels.size());
}

static void test_file_rejects_wrong_data()
{
    IconData box;
    std::string text;
    TEST_ASSERT_FALSE(imageFromFile(imageJson(2, 1, "/wAA"), box, text));
    TEST_ASSERT_FALSE(imageFromFile(imageJson(2, 1, "/wAA//#/"), box, text));
    TEST_ASSERT_FALSE(imageFromFile(imageJson(2, 1, ""), box, text));
    TEST_ASSERT_FALSE(imageFromFile(R"({"id":"i","x":0,"y":0,"width":1,"height":1,"pixels":[-5,4]})", box, text));
    TEST_ASSERT_FALSE(imageFromFile(R"({"id":"i","x":0,"y":0,"width":1,"height":1,"pixels":[99999,2000000000]})", box, text));
    for (const char* wrong : {"", "{}", "hello", R"({"blocks":5})", R"({"blocks":[{"pixels":"AAAA)", R"({"blocks":[)"})
    {
        FILE* file = layoutFile(wrong);
        TEST_ASSERT_FALSE(isLayout(file));
        std::fclose(file);
    }
}

// AAAA = czarny, /wAA = czerwony, AP8A = zielony, AAD/ = niebieski, //// = bialy
static void test_image_reads_all_fields()
{
    IconData box;
    TEST_ASSERT_TRUE(parseImageText(imageJson(3, 2, "/wAAAP8AAAD/////AAAAECAw"), box));
    TEST_ASSERT_EQUAL_STRING("img", box.id);
    TEST_ASSERT_EQUAL_UINT8(3, box.x);
    TEST_ASSERT_EQUAL_UINT8(4, box.y);
    TEST_ASSERT_EQUAL_UINT8(3, box.width);
    TEST_ASSERT_EQUAL_UINT8(2, box.height);
    TEST_ASSERT_EQUAL_size_t(6, box.pixels.size());
    assertPixel(box, 0, 255, 0, 0);
    assertPixel(box, 1, 0, 255, 0);
    assertPixel(box, 2, 0, 0, 255);
    assertPixel(box, 3, 255, 255, 255);
    assertPixel(box, 4, 0, 0, 0);
    assertPixel(box, 5, 16, 32, 48);
}

static void test_image_full_screen()
{
    std::string pixels;
    for (int i = 0; i < 64 * 64; i++) pixels += "/wAA";
    IconData box;
    TEST_ASSERT_TRUE(parseImageText(imageJson(64, 64, pixels), box));
    TEST_ASSERT_EQUAL_size_t(64 * 64, box.pixels.size());
    assertPixel(box, 0, 255, 0, 0);
    assertPixel(box, 64 * 64 - 1, 255, 0, 0);
}

static void test_image_rejects_wrong_length()
{
    IconData box;
    TEST_ASSERT_FALSE(parseImageText(imageJson(2, 1, ""), box));
    TEST_ASSERT_FALSE(parseImageText(imageJson(2, 1, "/wAA"), box));
    TEST_ASSERT_FALSE(parseImageText(imageJson(2, 1, "/wAA//8="), box));       // brakuje 1 bajtu
    TEST_ASSERT_FALSE(parseImageText(imageJson(2, 1, "/wAA////AA=="), box));   // 1 bajt za duzo
    TEST_ASSERT_FALSE(parseImageText(imageJson(2, 1, "/wAA////AAAA"), box));
}

static void test_image_rejects_wrong_character()
{
    IconData box;
    TEST_ASSERT_FALSE(parseImageText(imageJson(2, 1, "#wAA////"), box));
    TEST_ASSERT_FALSE(parseImageText(imageJson(2, 1, "/wAA//#/"), box));
    TEST_ASSERT_FALSE(parseImageText(imageJson(2, 1, "/wAA////#"), box));
}

static void test_image_rejects_missing_or_wrong_pixels()
{
    IconData box;
    TEST_ASSERT_FALSE(parseImageText(R"({"id":"img","x":0,"y":0,"width":1,"height":1})", box));
    TEST_ASSERT_FALSE(parseImageText(R"({"id":"img","x":0,"y":0,"width":1,"height":1,"pixels":123})", box));
    TEST_ASSERT_FALSE(parseImageText(R"({"id":"img","x":0,"y":0,"width":1,"height":1,"pixels":[255,0,0]})", box));
}

static void test_image_keeps_old_data_on_error()
{
    IconData box;
    TEST_ASSERT_TRUE(parseImageText(imageJson(1, 1, "/wAA"), box));
    TEST_ASSERT_FALSE(parseImageText(imageJson(2, 1, "AAAA//#/"), box));
    TEST_ASSERT_EQUAL_UINT8(1, box.width);
    TEST_ASSERT_EQUAL_size_t(1, box.pixels.size());
    assertPixel(box, 0, 255, 0, 0);
}

// ---------- pogoda ----------

// Prawdziwa odpowiedz Open-Meteo (Warszawa), troche skrocona
static const char* const kWeatherReply = R"({"latitude":52.23009,"longitude":21.017075,"utc_offset_seconds":3600,
"timezone":"Europe/Warsaw","elevation":113.0,
"current_units":{"time":"unixtime","interval":"seconds","temperature_2m":"°C","relative_humidity_2m":"%",
"weather_code":"wmo code","wind_speed_10m":"m/s","is_day":""},
"current":{"time":1798226100,"interval":900,"temperature_2m":4.2,"relative_humidity_2m":87,
"weather_code":3,"wind_speed_10m":1.40,"is_day":0},
"daily":{"time":[1798153200],"weather_code":[51],"uv_index_max":[0.35],"precipitation_probability_max":[27],
"precipitation_sum":[0.50],"snowfall_sum":[0.00]}})";

static void test_weather_reads_real_reply()
{
    std::array<WeatherData, 5> data{{
        {"temperature_2m", "C", 0},
        {"relative_humidity_2m", "%", 0},
        {"wind_speed_10m", "m/s", 1},
        {"weather_code", "", 0},
        {"is_day", "", 0},
    }};
    TEST_ASSERT_TRUE(parseWeather(kWeatherReply, data));
    for (const auto& m : data) { TEST_ASSERT_TRUE_MESSAGE(m.valid, m.key); }
    TEST_ASSERT_EQUAL_FLOAT(4.2f, data[0].value);
    TEST_ASSERT_EQUAL_FLOAT(87.0f, data[1].value);
    TEST_ASSERT_EQUAL_FLOAT(1.4f, data[2].value);
    TEST_ASSERT_EQUAL_FLOAT(3.0f, data[3].value);
    TEST_ASSERT_EQUAL_FLOAT(0.0f, data[4].value);     // 0 to tez poprawna wartosc
    // parser nie rusza tego, co wpisane w kodzie
    TEST_ASSERT_EQUAL_STRING("wind_speed_10m", data[2].key);
    TEST_ASSERT_EQUAL_STRING("m/s", data[2].unit);
    TEST_ASSERT_EQUAL_UINT8(1, data[2].decimals);
}

static void test_weather_order_in_table_does_not_matter()
{
    std::array<WeatherData, 2> data{{{"weather_code", "", 0}, {"temperature_2m", "C", 0}}};
    TEST_ASSERT_TRUE(parseWeather(kWeatherReply, data));
    TEST_ASSERT_EQUAL_FLOAT(3.0f, data[0].value);
    TEST_ASSERT_EQUAL_FLOAT(4.2f, data[1].value);
}

static void test_weather_reads_negative_value()
{
    std::array<WeatherData, 1> data{{{"temperature_2m", "C", 0}}};
    TEST_ASSERT_TRUE(parseWeather(R"({"current":{"temperature_2m":-12.7}})", data));
    TEST_ASSERT_TRUE(data[0].valid);
    TEST_ASSERT_EQUAL_FLOAT(-12.7f, data[0].value);
}

static void test_weather_missing_field_only_marks_that_field()
{
    std::array<WeatherData, 3> data{{{"temperature_2m", "C", 0}, {"nie_ma_takiego", "", 0}, {"weather_code", "", 0}}};
    TEST_ASSERT_TRUE(parseWeather(kWeatherReply, data));
    TEST_ASSERT_TRUE(data[0].valid);
    TEST_ASSERT_FALSE(data[1].valid);
    TEST_ASSERT_TRUE(data[2].valid);      // pola po brakujacym tez sa czytane
}

static void test_weather_wrong_type_is_not_valid()
{
    for (const char* value : {"\"4.2\"", "null", "true", "[]", "[\"4.2\"]", "{}"})
    {
        std::array<WeatherData, 1> data{{{"temperature_2m", "C", 0}}};
        const std::string text = std::string(R"({"current":{"temperature_2m":)") + value + "}}";
        TEST_ASSERT_TRUE_MESSAGE(parseWeather(text.c_str(), data), value);
        TEST_ASSERT_FALSE_MESSAGE(data[0].valid, value);
    }
}

static void test_weather_field_that_disappears_stops_being_valid()
{
    std::array<WeatherData, 1> data{{{"temperature_2m", "C", 0}}};
    TEST_ASSERT_TRUE(parseWeather(kWeatherReply, data));
    TEST_ASSERT_TRUE(data[0].valid);
    TEST_ASSERT_TRUE(parseWeather(R"({"current":{}})", data));
    TEST_ASSERT_FALSE(data[0].valid);
}

static const char* const kBadWeatherReplies[] = {
    "", "null", "[]", "{}", "{\"current\":", "<html>502 Bad Gateway</html>",
    R"({"current":null})", R"({"current":[]})", R"({"current":5})",
    R"({"reason":"Parameter 'latitude' and 'longitude' must have the same number of elements","error":true})",
    R"({"temperature_2m":4.2})",                         // poza "current"
    R"({"current_units":{"temperature_2m":4.2}})",
};

static void test_weather_bad_reply_keeps_old_data()
{
    std::array<WeatherData, 1> data{{{"temperature_2m", "C", 0}}};
    TEST_ASSERT_TRUE(parseWeather(kWeatherReply, data));
    TEST_ASSERT_FALSE(parseWeather(nullptr, data));
    for (const char* text : kBadWeatherReplies)
    {
        TEST_ASSERT_FALSE_MESSAGE(parseWeather(text, data), text);
        TEST_ASSERT_TRUE_MESSAGE(data[0].valid, text);
        TEST_ASSERT_EQUAL_FLOAT_MESSAGE(4.2f, data[0].value, text);
    }
}

static void test_weather_rejects_reply_cut_at_every_length()
{
    // np. zerwane Wi-Fi albo za maly bufor
    std::array<WeatherData, 1> data{{{"temperature_2m", "C", 0}}};
    const std::string full = kWeatherReply;
    for (size_t length = 0; length < full.size(); ++length)
    {
        TEST_ASSERT_FALSE(parseWeather(full.substr(0, length).c_str(), data));
    }
    TEST_ASSERT_FALSE(data[0].valid);
}

static void test_weather_reads_daily()
{
    // weather_code jest w obu sekcjach: teraz 3 (chmury), dzisiaj 51 (mzawka)
    std::array<WeatherData, 4> data{{
        {"weather_code", "", 0, "current"},
        {"weather_code", "", 0, "daily"},
        {"precipitation_probability_max", "%", 0, "daily"},
        {"precipitation_sum", "mm", 1, "daily"},
    }};
    TEST_ASSERT_TRUE(parseWeather(kWeatherReply, data));
    for (const auto& m : data) { TEST_ASSERT_TRUE_MESSAGE(m.valid, m.key); }
    TEST_ASSERT_EQUAL_FLOAT(3.0f, data[0].value);
    TEST_ASSERT_EQUAL_FLOAT(51.0f, data[1].value);
    TEST_ASSERT_EQUAL_FLOAT(27.0f, data[2].value);
    TEST_ASSERT_EQUAL_FLOAT(0.5f, data[3].value);
}

static void test_weather_daily_takes_the_first_day()
{
    std::array<WeatherData, 1> data{{{"weather_code", "", 0, "daily"}}};
    TEST_ASSERT_TRUE(parseWeather(R"({"current":{},"daily":{"weather_code":[61,0,71]}})", data));
    TEST_ASSERT_TRUE(data[0].valid);
    TEST_ASSERT_EQUAL_FLOAT(61.0f, data[0].value);
}

static void test_weather_without_daily_keeps_current()
{
    for (const char* text : {R"({"current":{"weather_code":3}})",
                             R"({"current":{"weather_code":3},"daily":null})",
                             R"({"current":{"weather_code":3},"daily":{"weather_code":[]}})",
                             R"({"current":{"weather_code":3},"daily":{"weather_code":[null]}})"})
    {
        std::array<WeatherData, 2> data{{{"weather_code", "", 0, "current"}, {"weather_code", "", 0, "daily"}}};
        TEST_ASSERT_TRUE_MESSAGE(parseWeather(text, data), text);
        TEST_ASSERT_TRUE_MESSAGE(data[0].valid, text);
        TEST_ASSERT_FALSE_MESSAGE(data[1].valid, text);
    }
}

static void test_weather_status_is_compared_as_text()
{
    // ten sam napis pod innym adresem: status == "daily" by go nie poznalo
    const std::string status = "daily";
    std::array<WeatherData, 1> data{{{"weather_code", "", 0, status.c_str()}}};
    TEST_ASSERT_TRUE(parseWeather(kWeatherReply, data));
    TEST_ASSERT_TRUE(data[0].valid);
}

static void test_weather_empty_table()
{
    TEST_ASSERT_TRUE(parseWeather(kWeatherReply, {}));
}

static int s_allocated = 0;    // ile blokow cJSON jeszcze nie oddal

static void test_weather_frees_all_memory()
{
    cJSON_Hooks counting = {
        [](size_t size) -> void* { ++s_allocated; return std::malloc(size); },
        [](void* block) { if (block != nullptr) { --s_allocated; } std::free(block); },
    };
    s_allocated = 0;
    cJSON_InitHooks(&counting);

    std::array<WeatherData, 2> data{{{"temperature_2m", "C", 0}, {"nie_ma_takiego", "", 0}}};
    parseWeather(kWeatherReply, data);
    const int afterGood = s_allocated;
    for (const char* text : kBadWeatherReplies) { parseWeather(text, data); }
    const int afterBad = s_allocated;

    cJSON_InitHooks(nullptr);    // przed asercjami, bo nieudana asercja wychodzi z testu
    TEST_ASSERT_EQUAL_INT_MESSAGE(0, afterGood, "wyciek po dobrej odpowiedzi");
    TEST_ASSERT_EQUAL_INT_MESSAGE(0, afterBad, "wyciek po zlej odpowiedzi");
}

// ---------- blok pogody ----------

static const char* const kWeatherBox = R"({"id":"uv","x":2,"y":12,"width":60,"height":7,"key":6,"label":"UV",
"font":"5x7","measureFont":"6x12","color":[10,20,30],"measureColor":[40,50,60]})";

static bool parseWeatherBoxText(const std::string& text, WeatherBoxData& box)
{
    cJSON* json = cJSON_Parse(text.c_str());
    TEST_ASSERT_NOT_NULL_MESSAGE(json, "literowka w JSON-ie w tescie");
    const bool ok = parseWeatherBox(json, box);
    cJSON_Delete(json);
    return ok;
}

// kWeatherBox z jedna podmiana, zeby w zlym tescie zepsuta byla tylko jedna rzecz
static std::string weatherBoxWith(const std::string& from, const std::string& to)
{
    std::string text = kWeatherBox;
    const size_t at = text.find(from);
    TEST_ASSERT_TRUE_MESSAGE(at != std::string::npos, from.c_str());
    return text.replace(at, from.size(), to);
}

static void test_weather_box_reads_all_fields()
{
    WeatherBoxData box;
    TEST_ASSERT_TRUE(parseWeatherBoxText(kWeatherBox, box));
    TEST_ASSERT_EQUAL_STRING("uv", box.id);           // nazwa bloku, nie numer pomiaru
    TEST_ASSERT_EQUAL_UINT8(6, box.measureid);
    TEST_ASSERT_EQUAL_UINT8(2, box.x);
    TEST_ASSERT_EQUAL_UINT8(12, box.y);
    TEST_ASSERT_EQUAL_UINT8(60, box.width);
    TEST_ASSERT_EQUAL_UINT8(7, box.height);
    TEST_ASSERT_EQUAL_STRING("UV", box.label);
    TEST_ASSERT_EQUAL_STRING("5x7", box.font);
    TEST_ASSERT_EQUAL_STRING("6x12", box.measureFont);
    const uint8_t color[] = {10, 20, 30};
    const uint8_t measureColor[] = {40, 50, 60};
    TEST_ASSERT_EQUAL_UINT8_ARRAY(color, box.color.data(), 3);
    TEST_ASSERT_EQUAL_UINT8_ARRAY(measureColor, box.measureColor.data(), 3);
}

static void test_weather_box_rejects_missing_field()
{
    // zmieniona nazwa = tego pola nie ma
    for (const char* name : {"key", "label", "font", "measureFont", "color", "measureColor"})
    {
        WeatherBoxData box;
        const std::string quoted = std::string("\"") + name + "\":";
        TEST_ASSERT_FALSE_MESSAGE(parseWeatherBoxText(weatherBoxWith(quoted, "\"brak\":"), box), name);
    }
}

static void test_weather_box_rejects_wrong_key()
{
    for (const char* key : {"\"6\"", "\"uv_index_max\"", "-1", "256", "null"})
    {
        WeatherBoxData box;
        TEST_ASSERT_FALSE_MESSAGE(parseWeatherBoxText(weatherBoxWith("\"key\":6", std::string("\"key\":") + key), box), key);
    }
}

static void test_weather_box_keeps_old_data_on_error()
{
    WeatherBoxData box;
    TEST_ASSERT_TRUE(parseWeatherBoxText(kWeatherBox, box));
    // measureFont jest czytany na koncu: reszta jest juz wtedy wczytana, ale nie moze trafic do box
    std::string text = weatherBoxWith("\"key\":6", "\"key\":1");
    text.replace(text.find("\"6x12\""), 6, "5");
    TEST_ASSERT_FALSE(parseWeatherBoxText(text, box));
    TEST_ASSERT_EQUAL_UINT8(6, box.measureid);
}

int main()
{
    UNITY_BEGIN();
    RUN_TEST(test_text_normal);
    RUN_TEST(test_text_normal_polish);
    RUN_TEST(test_text_empty);
    RUN_TEST(test_text_reads_all_fields);
    RUN_TEST(test_text_rejects_empty_text_or_font);
    RUN_TEST(test_text_rejects_missing_field);
    RUN_TEST(test_text_rejects_wrong_types);
    RUN_TEST(test_text_length_limits);
    RUN_TEST(test_text_keeps_old_data_on_error);
    RUN_TEST(test_text_rejects_non_object);


    RUN_TEST(test_separator_reads_all_fields);
    RUN_TEST(test_separator_accepts_x_0_and_255);
    RUN_TEST(test_separator_rejects_x_out_of_range);
    RUN_TEST(test_separator_rejects_missing_x);
    RUN_TEST(test_separator_rejects_x_as_text);
    RUN_TEST(test_separator_rejects_size_0);
    RUN_TEST(test_separator_rejects_bad_color);
    RUN_TEST(test_separator_rejects_missing_id);
    RUN_TEST(test_separator_id_length_limit);
    RUN_TEST(test_separator_keeps_old_data_on_error);
    RUN_TEST(test_separator_rejects_non_object);

    RUN_TEST(test_system_reads_all_fields);
    RUN_TEST(test_system_accepts_res_above_255);
    RUN_TEST(test_system_rejects_missing_field);
    RUN_TEST(test_system_rejects_xres_0);
    RUN_TEST(test_system_rejects_yres_0);
    RUN_TEST(test_system_rejects_res_out_of_range);
    RUN_TEST(test_system_rejects_version_as_number);
    RUN_TEST(test_system_version_length_limit);
    RUN_TEST(test_system_keeps_old_data_on_error);
    RUN_TEST(test_system_rejects_non_object);

    RUN_TEST(test_edge_empty_input);
    RUN_TEST(test_edge_json_but_not_object);
    RUN_TEST(test_edge_unreadable_data);
    RUN_TEST(test_edge_damaged_braces);
    RUN_TEST(test_edge_damaged_syntax);
    RUN_TEST(test_edge_truncated_at_every_length);
    RUN_TEST(test_edge_every_byte_corrupted);
    RUN_TEST(test_edge_weird_keys_are_not_matched);
    RUN_TEST(test_edge_unknown_extra_keys_are_ignored);
    RUN_TEST(test_edge_wrong_types);
    RUN_TEST(test_edge_huge_numbers);
    RUN_TEST(test_edge_very_long_text);

    RUN_TEST(test_separator_rejects_empty_id);

    RUN_TEST(test_image_reads_all_fields);
    RUN_TEST(test_image_full_screen);
    RUN_TEST(test_image_rejects_wrong_length);
    RUN_TEST(test_image_rejects_wrong_character);
    RUN_TEST(test_image_rejects_missing_or_wrong_pixels);
    RUN_TEST(test_clock_reads_all_fields);
    RUN_TEST(test_weather_reads_utc_offset);
    RUN_TEST(test_file_image_same_as_from_text);
    RUN_TEST(test_file_text_without_pictures_is_unchanged);
    RUN_TEST(test_file_image_spaces_and_order);
    RUN_TEST(test_file_rejects_wrong_data);
    RUN_TEST(test_image_keeps_old_data_on_error);

    RUN_TEST(test_weather_reads_real_reply);
    RUN_TEST(test_weather_order_in_table_does_not_matter);
    RUN_TEST(test_weather_reads_negative_value);
    RUN_TEST(test_weather_missing_field_only_marks_that_field);
    RUN_TEST(test_weather_wrong_type_is_not_valid);
    RUN_TEST(test_weather_field_that_disappears_stops_being_valid);
    RUN_TEST(test_weather_bad_reply_keeps_old_data);
    RUN_TEST(test_weather_rejects_reply_cut_at_every_length);
    RUN_TEST(test_weather_reads_daily);
    RUN_TEST(test_weather_daily_takes_the_first_day);
    RUN_TEST(test_weather_without_daily_keeps_current);
    RUN_TEST(test_weather_status_is_compared_as_text);
    RUN_TEST(test_weather_empty_table);
    RUN_TEST(test_weather_frees_all_memory);

    RUN_TEST(test_weather_box_reads_all_fields);
    RUN_TEST(test_weather_box_rejects_missing_field);
    RUN_TEST(test_weather_box_rejects_wrong_key);
    RUN_TEST(test_weather_box_keeps_old_data_on_error);

    return UNITY_END();
}
