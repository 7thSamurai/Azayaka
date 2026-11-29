// SPDX-FileCopyrightText: 2020-2026 Zachary Collins
//
// SPDX-License-Identifier: MIT

#include <gtest/gtest.h>

#include "common/binary_file.hpp"
#include "common/color.hpp"
#include "common/endian.hpp"
#include "common/file_utils.hpp"
#include "common/hash.hpp"
#include "common/ini_file.hpp"
#include "common/parser.hpp"
#include "common/string_utils.hpp"
#include "tests/test_helpers.hpp"

#include <chrono>
#include <fstream>
#include <string>
#include <vector>

using TestHelpers::TempDir;

namespace {

class TestFlagOption : public Option {
public:
    TestFlagOption(const std::string &long_opt, char short_opt, int args, bool &flag, std::string &captured)
        : Option(long_opt, short_opt, args), flag_(flag), captured_(captured) {}

    std::string get_description() const override {
        return "Test option";
    }

    void set(char **argv, int index) override {
        flag_ = true;
        if (get_num_of_args() > 0)
            captured_ = argv[index + 1];
    }

private:
    bool &flag_;
    std::string &captured_;
};

} // namespace

TEST(ColorTest, DefaultAndParameterizedConstructors) {
    Color def;
    EXPECT_EQ(def.r, 0x00);
    EXPECT_EQ(def.g, 0x00);
    EXPECT_EQ(def.b, 0x00);
    EXPECT_EQ(def.a, 0xFF);

    Color c(10, 20, 30, 40);
    EXPECT_EQ(c.r, 10);
    EXPECT_EQ(c.g, 20);
    EXPECT_EQ(c.b, 30);
    EXPECT_EQ(c.a, 40);
    EXPECT_EQ(c[0], 10);
    EXPECT_EQ(c[1], 20);
    EXPECT_EQ(c[2], 30);
    EXPECT_EQ(c[3], 40);

    c[0] = 96;
    c[1] = 97;
    c[2] = 98;
    c[3] = 99;
    EXPECT_EQ(c.r, 96);
    EXPECT_EQ(c.g, 97);
    EXPECT_EQ(c.b, 98);
    EXPECT_EQ(c.a, 99);

    EXPECT_DEATH(c[4], "i < 4");
}

TEST(ColorTest, EqualityOperators) {
    Color a(1, 2, 3, 4);
    Color b(1, 2, 3, 4);
    Color c(1, 2, 3, 5);

    EXPECT_TRUE(a == b);
    EXPECT_FALSE(a != b);
    EXPECT_FALSE(a == c);
    EXPECT_TRUE(a != c);
}

TEST(EndianTest, LittleEndianHelpers) {
#if IS_BIG_ENDIAN == 1
    EXPECT_EQ(little16(0x1234), 0x3412);
    EXPECT_EQ(little32(0x12345678u), 0x78563412u);
    EXPECT_EQ(little64(0x0123456789ABCDEFull), 0xEFCDAB8967452301ull);
#else
    EXPECT_EQ(little16(0x1234), 0x1234);
    EXPECT_EQ(little32(0x12345678u), 0x12345678u);
    EXPECT_EQ(little64(0x0123456789ABCDEFull), 0x0123456789ABCDEFull);
#endif
}

TEST(HashTest, Crc32BufferAndFile) {
    const u8 empty[1] = {};
    EXPECT_EQ(Common::crc32(empty, 0), 0x00000000u);

    const char *msg = "123456789";
    EXPECT_EQ(Common::crc32(reinterpret_cast<const u8 *>(msg), 9), 0xCBF43926u);

    TempDir dir("azayaka_crc");
    std::string file_path = dir.file("data.bin");
    {
        std::ofstream out(file_path, std::ios::binary);
        out.write(msg, 9);
    }

    EXPECT_EQ(Common::crc32(file_path), 0xCBF43926u);
    EXPECT_EQ(Common::crc32(dir.file("missing.bin")), 0u);
}

TEST(StringUtilsTest, HexAndCaseAndNumericChecks) {
    EXPECT_EQ(StringUtils::hex(0x5A, 2), "5a");
    EXPECT_EQ(StringUtils::hex(0x00FF, 4), "00ff");
    EXPECT_EQ(StringUtils::hex<u8>(0x0A), "0a");
    EXPECT_EQ(StringUtils::hex<u16>(0x1234), "1234");

    EXPECT_EQ(StringUtils::as_hex('0'), 0);
    EXPECT_EQ(StringUtils::as_hex('9'), 9);
    EXPECT_EQ(StringUtils::as_hex('A'), 10);
    EXPECT_EQ(StringUtils::as_hex('F'), 15);

    EXPECT_EQ(StringUtils::from_hex("$1A"), 0x1A);
    EXPECT_EQ(StringUtils::from_hex("0X2F"), 0x2F);
    EXPECT_EQ(StringUtils::from_hex("invalid"), -1);

    EXPECT_TRUE(StringUtils::is_a_num10("0123456789"));
    EXPECT_FALSE(StringUtils::is_a_num10("12a4"));

    EXPECT_TRUE(StringUtils::is_a_num16("0123456789abcdefABCDEF"));
    EXPECT_FALSE(StringUtils::is_a_num16("12G4"));

    EXPECT_EQ(StringUtils::ftos(3.14159f, 2), "3.14");
    EXPECT_EQ(StringUtils::to_lower("AzAyAkA"), "azayaka");
    EXPECT_EQ(StringUtils::to_upper("AzAyAkA"), "AZAYAKA");

    EXPECT_EQ(StringUtils::format_seconds(std::chrono::milliseconds(450)), "450 ms");
    EXPECT_EQ(StringUtils::format_seconds(std::chrono::milliseconds(2500)), "2.5 s");
}

TEST(BinaryFileTest, WriteReadSeekAndTell) {
    TempDir dir("azayaka_binfile");
    std::string path = dir.file("test.bin");

    {
        BinaryFile wf(path, BinaryFile::Mode_Write);
        ASSERT_TRUE(wf.is_open());
        wf.write8(0xAB);
        wf.write16(0x1234);
        wf.write32(0x89ABCDEFu);
        wf.write64(0x0123456789ABCDEFull);
        const char payload[4] = {'A', 'Z', 'Y', 'K'};
        EXPECT_TRUE(wf.write(payload, 4));
    }

    {
        BinaryFile rf(path, BinaryFile::Mode_Read);
        ASSERT_TRUE(rf.is_open());
        EXPECT_EQ(rf.size(), 1u + 2u + 4u + 8u + 4u);
        EXPECT_EQ(rf.read8(), 0xAB);
        EXPECT_EQ(rf.read16(), 0x1234);
        EXPECT_EQ(rf.read32(), 0x89ABCDEFu);
        EXPECT_EQ(rf.read64(), 0x0123456789ABCDEFull);

        char payload[4] = {};
        EXPECT_TRUE(rf.read(payload, 4));
        EXPECT_EQ(std::string(payload, 4), "AZYK");

        rf.seek(1, BinaryFile::Pos_Beg);
        EXPECT_EQ(rf.tell(), 1u);
        EXPECT_EQ(rf.read16(), 0x1234);
    }
}

TEST(IniFileTest, SaveAndLoadRoundTrip) {
    TempDir dir("azayaka_ini");
    std::string path = dir.file("config.ini");

    {
        IniFile ini;
        auto *audio = ini.get_or_create_section("Audio");
        audio->set_str("Driver", "SDL3");
        audio->set_int("SampleRate", 44100);
        audio->set_bool("Enabled", true);

        auto *video = ini.get_or_create_section("Video");
        video->set_bool("LockAspect", false);

        ASSERT_EQ(ini.save(path), 0);
    }

    {
        IniFile loaded;
        ASSERT_EQ(loaded.load(path), 0);

        auto *audio = loaded.get_section("Audio");
        ASSERT_NE(audio, nullptr);
        EXPECT_TRUE(audio->has_key("Driver"));
        EXPECT_EQ(audio->get_str("Driver"), "SDL3");
        EXPECT_EQ(audio->get_int("SampleRate"), 44100);
        EXPECT_TRUE(audio->get_bool("Enabled", false));
        EXPECT_EQ(audio->get_int("MissingInt", 99), 99);
        EXPECT_EQ(audio->get_str("MissingStr", "fallback"), "fallback");

        auto *video = loaded.get_section("Video");
        ASSERT_NE(video, nullptr);
        EXPECT_FALSE(video->get_bool("LockAspect", true));
        EXPECT_EQ(loaded.get_section("NonExistent"), nullptr);
    }

    IniFile missing;
    EXPECT_EQ(missing.load(dir.file("does_not_exist.ini")), -1);
}

TEST(ParserTest, ParsesLongAndShortOptionsAndErrors) {
    bool verbose = false;
    bool scale_set = false;
    std::string unused;
    std::string scale_val;

    TestFlagOption verbose_opt("verbose", 'v', 0, verbose, unused);
    TestFlagOption scale_opt("scale", 's', 1, scale_set, scale_val);

    Parser parser;
    parser.add_option(&verbose_opt);
    parser.add_option(&scale_opt);

    char arg0[] = "prog";
    char arg1[] = "--verbose";
    char arg2[] = "-s";
    char arg3[] = "4";
    char arg4[] = "--unknown";
    char *argv[] = {arg0, arg1, arg2, arg3, arg4};

    int idx = 1;
    EXPECT_EQ(parser.parse(5, argv, idx), 0);
    EXPECT_TRUE(verbose);
    EXPECT_EQ(idx, 1);

    idx = 2;
    EXPECT_EQ(parser.parse(5, argv, idx), 0);
    EXPECT_TRUE(scale_set);
    EXPECT_EQ(scale_val, "4");
    EXPECT_EQ(idx, 3);

    idx = 4;
    EXPECT_EQ(parser.parse(5, argv, idx), -1);

    // Missing argument for -s at end of argv
    char *short_argv[] = {arg0, arg2};
    idx = 1;
    EXPECT_EQ(parser.parse(2, short_argv, idx), -1);
}

TEST(FileUtilsTest, ExtensionsExistenceListAndNextPath) {
    EXPECT_EQ(File::remove_extension("/tmp/game.gb"), "/tmp/game");
    EXPECT_EQ(File::get_extension("/tmp/game.gbc"), ".gbc");

    TempDir dir("azayaka_files");
    std::string base = dir.file("shot.bmp");
    std::string f1 = dir.file("shot - 1.bmp");
    std::string f2 = dir.file("shot - 2.bmp");
    std::ofstream(f1).put('x');
    std::ofstream(f2).put('y');

    EXPECT_TRUE(File::exists(f1));
    EXPECT_FALSE(File::exists(dir.file("missing.bmp")));
    EXPECT_TRUE(File::is_directory(dir.path().string()));
    EXPECT_FALSE(File::is_directory(f1));

    std::vector<std::string> files;
    File::list_files(dir.path().string(), files);
    EXPECT_EQ(files.size(), 2u);

    EXPECT_EQ(File::get_next_path(base), dir.file("shot - 3.bmp"));
}
