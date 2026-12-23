// Testy parsera na PC. Ten main() nigdy nie trafia na ESP32.
// W zlych testach zepsuta jest tylko jedna rzecz, zeby bylo wiadomo, co parser odrzucil.
#include "layout_parser.hpp"
#include "unity.h"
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
    RUN_TEST(test_image_keeps_old_data_on_error);

    return UNITY_END();
}
