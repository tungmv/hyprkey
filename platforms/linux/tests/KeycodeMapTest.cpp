// Unit tests for KeycodeMap.h
// Tests X11/Wayland keysym to engine keycode mapping

#include <gtest/gtest.h>
#include "../src/KeycodeMap.h"

using namespace KeycodeMap;

// =============================================================================
// Letter Key Mapping Tests
// =============================================================================

TEST(KeycodeMapTest, LowercaseLetters) {
    // Test all lowercase letters map correctly
    EXPECT_EQ(keysymToKeycode(XKB_KEY_a), EngineKey::A);
    EXPECT_EQ(keysymToKeycode(XKB_KEY_b), EngineKey::B);
    EXPECT_EQ(keysymToKeycode(XKB_KEY_c), EngineKey::C);
    EXPECT_EQ(keysymToKeycode(XKB_KEY_d), EngineKey::D);
    EXPECT_EQ(keysymToKeycode(XKB_KEY_e), EngineKey::E);
    EXPECT_EQ(keysymToKeycode(XKB_KEY_f), EngineKey::F);
    EXPECT_EQ(keysymToKeycode(XKB_KEY_g), EngineKey::G);
    EXPECT_EQ(keysymToKeycode(XKB_KEY_h), EngineKey::H);
    EXPECT_EQ(keysymToKeycode(XKB_KEY_i), EngineKey::I);
    EXPECT_EQ(keysymToKeycode(XKB_KEY_j), EngineKey::J);
    EXPECT_EQ(keysymToKeycode(XKB_KEY_k), EngineKey::K);
    EXPECT_EQ(keysymToKeycode(XKB_KEY_l), EngineKey::L);
    EXPECT_EQ(keysymToKeycode(XKB_KEY_m), EngineKey::M);
    EXPECT_EQ(keysymToKeycode(XKB_KEY_n), EngineKey::N);
    EXPECT_EQ(keysymToKeycode(XKB_KEY_o), EngineKey::O);
    EXPECT_EQ(keysymToKeycode(XKB_KEY_p), EngineKey::P);
    EXPECT_EQ(keysymToKeycode(XKB_KEY_q), EngineKey::Q);
    EXPECT_EQ(keysymToKeycode(XKB_KEY_r), EngineKey::R);
    EXPECT_EQ(keysymToKeycode(XKB_KEY_s), EngineKey::S);
    EXPECT_EQ(keysymToKeycode(XKB_KEY_t), EngineKey::T);
    EXPECT_EQ(keysymToKeycode(XKB_KEY_u), EngineKey::U);
    EXPECT_EQ(keysymToKeycode(XKB_KEY_v), EngineKey::V);
    EXPECT_EQ(keysymToKeycode(XKB_KEY_w), EngineKey::W);
    EXPECT_EQ(keysymToKeycode(XKB_KEY_x), EngineKey::X);
    EXPECT_EQ(keysymToKeycode(XKB_KEY_y), EngineKey::Y);
    EXPECT_EQ(keysymToKeycode(XKB_KEY_z), EngineKey::Z);
}

TEST(KeycodeMapTest, UppercaseLetters) {
    // Test uppercase letters map to same keycode as lowercase
    EXPECT_EQ(keysymToKeycode(XKB_KEY_A), EngineKey::A);
    EXPECT_EQ(keysymToKeycode(XKB_KEY_B), EngineKey::B);
    EXPECT_EQ(keysymToKeycode(XKB_KEY_S), EngineKey::S);
    EXPECT_EQ(keysymToKeycode(XKB_KEY_Z), EngineKey::Z);
}

// =============================================================================
// Number Key Mapping Tests
// =============================================================================

TEST(KeycodeMapTest, NumberKeys) {
    EXPECT_EQ(keysymToKeycode(XKB_KEY_0), EngineKey::N0);
    EXPECT_EQ(keysymToKeycode(XKB_KEY_1), EngineKey::N1);
    EXPECT_EQ(keysymToKeycode(XKB_KEY_2), EngineKey::N2);
    EXPECT_EQ(keysymToKeycode(XKB_KEY_3), EngineKey::N3);
    EXPECT_EQ(keysymToKeycode(XKB_KEY_4), EngineKey::N4);
    EXPECT_EQ(keysymToKeycode(XKB_KEY_5), EngineKey::N5);
    EXPECT_EQ(keysymToKeycode(XKB_KEY_6), EngineKey::N6);
    EXPECT_EQ(keysymToKeycode(XKB_KEY_7), EngineKey::N7);
    EXPECT_EQ(keysymToKeycode(XKB_KEY_8), EngineKey::N8);
    EXPECT_EQ(keysymToKeycode(XKB_KEY_9), EngineKey::N9);
}

TEST(KeycodeMapTest, ShiftedNumberSymbols) {
    // Shifted number keys should map to same keycode (for VNI mode)
    EXPECT_EQ(keysymToKeycode(XKB_KEY_exclam), EngineKey::N1);      // !
    EXPECT_EQ(keysymToKeycode(XKB_KEY_at), EngineKey::N2);          // @
    EXPECT_EQ(keysymToKeycode(XKB_KEY_numbersign), EngineKey::N3);  // #
    EXPECT_EQ(keysymToKeycode(XKB_KEY_dollar), EngineKey::N4);      // $
    EXPECT_EQ(keysymToKeycode(XKB_KEY_percent), EngineKey::N5);     // %
    EXPECT_EQ(keysymToKeycode(XKB_KEY_asciicircum), EngineKey::N6); // ^
    EXPECT_EQ(keysymToKeycode(XKB_KEY_ampersand), EngineKey::N7);   // &
    EXPECT_EQ(keysymToKeycode(XKB_KEY_asterisk), EngineKey::N8);    // *
    EXPECT_EQ(keysymToKeycode(XKB_KEY_parenleft), EngineKey::N9);   // (
    EXPECT_EQ(keysymToKeycode(XKB_KEY_parenright), EngineKey::N0);  // )
}

// =============================================================================
// Punctuation Key Mapping Tests
// =============================================================================

TEST(KeycodeMapTest, PunctuationKeys) {
    EXPECT_EQ(keysymToKeycode(XKB_KEY_space), EngineKey::SPACE);
    EXPECT_EQ(keysymToKeycode(XKB_KEY_Return), EngineKey::RETURN);
    EXPECT_EQ(keysymToKeycode(XKB_KEY_Tab), EngineKey::TAB);
    EXPECT_EQ(keysymToKeycode(XKB_KEY_BackSpace), EngineKey::DELETE);
    EXPECT_EQ(keysymToKeycode(XKB_KEY_Escape), EngineKey::ESC);
    EXPECT_EQ(keysymToKeycode(XKB_KEY_comma), EngineKey::COMMA);
    EXPECT_EQ(keysymToKeycode(XKB_KEY_period), EngineKey::DOT);
    EXPECT_EQ(keysymToKeycode(XKB_KEY_slash), EngineKey::SLASH);
    EXPECT_EQ(keysymToKeycode(XKB_KEY_semicolon), EngineKey::SEMICOLON);
    EXPECT_EQ(keysymToKeycode(XKB_KEY_apostrophe), EngineKey::QUOTE);
}

TEST(KeycodeMapTest, BracketKeys) {
    EXPECT_EQ(keysymToKeycode(XKB_KEY_bracketleft), EngineKey::LBRACKET);
    EXPECT_EQ(keysymToKeycode(XKB_KEY_bracketright), EngineKey::RBRACKET);
    EXPECT_EQ(keysymToKeycode(XKB_KEY_braceleft), EngineKey::LBRACKET);
    EXPECT_EQ(keysymToKeycode(XKB_KEY_braceright), EngineKey::RBRACKET);
}

// =============================================================================
// Arrow Key Mapping Tests
// =============================================================================

TEST(KeycodeMapTest, ArrowKeys) {
    EXPECT_EQ(keysymToKeycode(XKB_KEY_Left), EngineKey::LEFT);
    EXPECT_EQ(keysymToKeycode(XKB_KEY_Right), EngineKey::RIGHT);
    EXPECT_EQ(keysymToKeycode(XKB_KEY_Up), EngineKey::UP);
    EXPECT_EQ(keysymToKeycode(XKB_KEY_Down), EngineKey::DOWN);
}

// =============================================================================
// Unknown Key Tests
// =============================================================================

TEST(KeycodeMapTest, UnknownKeysReturnUnknown) {
    // Function keys, multimedia keys, etc. should return UNKNOWN
    EXPECT_EQ(keysymToKeycode(XKB_KEY_F1), EngineKey::UNKNOWN);
    EXPECT_EQ(keysymToKeycode(XKB_KEY_F12), EngineKey::UNKNOWN);
    EXPECT_EQ(keysymToKeycode(XKB_KEY_Home), EngineKey::UNKNOWN);
    EXPECT_EQ(keysymToKeycode(XKB_KEY_End), EngineKey::UNKNOWN);
    EXPECT_EQ(keysymToKeycode(XKB_KEY_Insert), EngineKey::UNKNOWN);
    EXPECT_EQ(keysymToKeycode(XKB_KEY_Delete), EngineKey::UNKNOWN);
    EXPECT_EQ(keysymToKeycode(0x12345), EngineKey::UNKNOWN);  // Invalid keysym
}

// =============================================================================
// Break Key Detection Tests
// =============================================================================

TEST(KeycodeMapTest, BreakKeysDetected) {
    // Word boundary keys should be detected
    EXPECT_TRUE(isBreakKey(XKB_KEY_space));
    EXPECT_TRUE(isBreakKey(XKB_KEY_Tab));
    EXPECT_TRUE(isBreakKey(XKB_KEY_Return));
    EXPECT_TRUE(isBreakKey(XKB_KEY_Escape));
    EXPECT_TRUE(isBreakKey(XKB_KEY_comma));
    EXPECT_TRUE(isBreakKey(XKB_KEY_period));
    EXPECT_TRUE(isBreakKey(XKB_KEY_slash));
    EXPECT_TRUE(isBreakKey(XKB_KEY_semicolon));
    EXPECT_TRUE(isBreakKey(XKB_KEY_Left));
    EXPECT_TRUE(isBreakKey(XKB_KEY_Right));
    EXPECT_TRUE(isBreakKey(XKB_KEY_Up));
    EXPECT_TRUE(isBreakKey(XKB_KEY_Down));
}

TEST(KeycodeMapTest, NonBreakKeysNotDetected) {
    // Letters and numbers are NOT break keys
    EXPECT_FALSE(isBreakKey(XKB_KEY_a));
    EXPECT_FALSE(isBreakKey(XKB_KEY_A));
    EXPECT_FALSE(isBreakKey(XKB_KEY_z));
    EXPECT_FALSE(isBreakKey(XKB_KEY_0));
    EXPECT_FALSE(isBreakKey(XKB_KEY_9));
}

// =============================================================================
// Letter Key Detection Tests
// =============================================================================

TEST(KeycodeMapTest, LetterKeysDetected) {
    EXPECT_TRUE(isLetterKey(XKB_KEY_a));
    EXPECT_TRUE(isLetterKey(XKB_KEY_A));
    EXPECT_TRUE(isLetterKey(XKB_KEY_z));
    EXPECT_TRUE(isLetterKey(XKB_KEY_Z));
    EXPECT_TRUE(isLetterKey(XKB_KEY_m));
    EXPECT_TRUE(isLetterKey(XKB_KEY_M));
}

TEST(KeycodeMapTest, NonLetterKeysNotDetected) {
    EXPECT_FALSE(isLetterKey(XKB_KEY_0));
    EXPECT_FALSE(isLetterKey(XKB_KEY_9));
    EXPECT_FALSE(isLetterKey(XKB_KEY_space));
    EXPECT_FALSE(isLetterKey(XKB_KEY_comma));
    EXPECT_FALSE(isLetterKey(XKB_KEY_Return));
}

// =============================================================================
// Number Key Detection Tests
// =============================================================================

TEST(KeycodeMapTest, NumberKeysDetected) {
    EXPECT_TRUE(isNumberKey(XKB_KEY_0));
    EXPECT_TRUE(isNumberKey(XKB_KEY_1));
    EXPECT_TRUE(isNumberKey(XKB_KEY_5));
    EXPECT_TRUE(isNumberKey(XKB_KEY_9));
}

TEST(KeycodeMapTest, NonNumberKeysNotDetected) {
    EXPECT_FALSE(isNumberKey(XKB_KEY_a));
    EXPECT_FALSE(isNumberKey(XKB_KEY_space));
    EXPECT_FALSE(isNumberKey(XKB_KEY_exclam));  // Shifted numbers are not "number keys"
}

// =============================================================================
// Vietnamese IME Specific Tests
// =============================================================================

TEST(KeycodeMapTest, TelexToneKeys) {
    // Telex tone keys: s, f, r, x, j
    EXPECT_EQ(keysymToKeycode(XKB_KEY_s), EngineKey::S);  // sắc
    EXPECT_EQ(keysymToKeycode(XKB_KEY_f), EngineKey::F);  // huyền
    EXPECT_EQ(keysymToKeycode(XKB_KEY_r), EngineKey::R);  // hỏi
    EXPECT_EQ(keysymToKeycode(XKB_KEY_x), EngineKey::X);  // ngã
    EXPECT_EQ(keysymToKeycode(XKB_KEY_j), EngineKey::J);  // nặng
}

TEST(KeycodeMapTest, TelexVowelKeys) {
    // Telex vowel modifier keys: a, e, o, w
    EXPECT_EQ(keysymToKeycode(XKB_KEY_a), EngineKey::A);  // â (aa)
    EXPECT_EQ(keysymToKeycode(XKB_KEY_e), EngineKey::E);  // ê (ee)
    EXPECT_EQ(keysymToKeycode(XKB_KEY_o), EngineKey::O);  // ô (oo)
    EXPECT_EQ(keysymToKeycode(XKB_KEY_w), EngineKey::W);  // ư, ơ (uw, ow)
}

TEST(KeycodeMapTest, VNIToneKeys) {
    // VNI uses number keys 1-5 for tones
    EXPECT_EQ(keysymToKeycode(XKB_KEY_1), EngineKey::N1);  // sắc
    EXPECT_EQ(keysymToKeycode(XKB_KEY_2), EngineKey::N2);  // huyền
    EXPECT_EQ(keysymToKeycode(XKB_KEY_3), EngineKey::N3);  // hỏi
    EXPECT_EQ(keysymToKeycode(XKB_KEY_4), EngineKey::N4);  // ngã
    EXPECT_EQ(keysymToKeycode(XKB_KEY_5), EngineKey::N5);  // nặng
}

TEST(KeycodeMapTest, VNIVowelKeys) {
    // VNI uses 6, 7, 8 for vowel modifications
    EXPECT_EQ(keysymToKeycode(XKB_KEY_6), EngineKey::N6);  // â, ô, ê
    EXPECT_EQ(keysymToKeycode(XKB_KEY_7), EngineKey::N7);  // ư, ơ
    EXPECT_EQ(keysymToKeycode(XKB_KEY_8), EngineKey::N8);  // ă
}

// =============================================================================
// Main
// =============================================================================

int main(int argc, char **argv) {
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
