// Copyright (C) 2026 ~ 2026 Uniontech Software Technology Co.,Ltd
// SPDX-FileCopyrightText: 2022 UnionTech Software Technology Co., Ltd.
//
// SPDX-License-Identifier: GPL-3.0-or-later

#include "ut_vt102emulation_test.h"

#include "Vt102Emulation.h"

#include <QObject>
#include <QString>

#include <cstring>

UT_Vt102Emulation_Test::UT_Vt102Emulation_Test()
{
}

void UT_Vt102Emulation_Test::SetUp()
{
}

void UT_Vt102Emulation_Test::TearDown()
{
}

#ifdef UT_VT102EMULATION_TEST

/*
 * Helper: call a method on Vt102Emulation and capture the sendData output.
 * The connection is automatically disconnected when the scope ends.
 */
#define CAPTURE_SEND_DATA(emu, method_call) \
    QByteArray captured; \
    { \
        QMetaObject::Connection conn = \
            QObject::connect(&(emu), &Konsole::Emulation::sendData, \
                [&captured](const char *data, int len) { \
                    captured.append(data, len); \
                }); \
        method_call; \
        QObject::disconnect(conn); \
    }

/*
 * Feed an escape sequence to Vt102Emulation via receiveChar and capture output.
 */
#define FEED_AND_CAPTURE(emu, seq) \
    QByteArray captured; \
    { \
        QMetaObject::Connection conn = \
            QObject::connect(&(emu), &Konsole::Emulation::sendData, \
                [&captured](const char *data, int len) { \
                    captured.append(data, len); \
                }); \
        for (const char *p = (seq); *p != '\0'; ++p) \
            (emu).receiveChar(static_cast<wchar_t>(*p)); \
        QObject::disconnect(conn); \
    }

/*
 * AC-T-11-01 / AC-T-11-05: DA1 should report VT220 level (62) as first parameter.
 */
TEST_F(UT_Vt102Emulation_Test, TestReportTerminalType_DA1_VT220Level)
{
    Konsole::Vt102Emulation emu;

    CAPTURE_SEND_DATA(emu, emu.reportTerminalType())

    ASSERT_FALSE(captured.isEmpty());
    EXPECT_NE(captured.indexOf("\033[?62;"), -1);
}

/*
 * AC-T-11-05: DA1 must NOT contain SIXEL capability bit (;4).
 */
TEST_F(UT_Vt102Emulation_Test, TestReportTerminalType_DA1_NoSixel)
{
    Konsole::Vt102Emulation emu;

    CAPTURE_SEND_DATA(emu, emu.reportTerminalType())

    ASSERT_FALSE(captured.isEmpty());
    EXPECT_EQ(captured.indexOf(";4"), -1);
}

/*
 * AC-T-11-05: DA1 should contain exactly "62;1;22" capability set.
 */
TEST_F(UT_Vt102Emulation_Test, TestReportTerminalType_DA1_OnlyRealCaps)
{
    Konsole::Vt102Emulation emu;

    CAPTURE_SEND_DATA(emu, emu.reportTerminalType())

    ASSERT_FALSE(captured.isEmpty());
    EXPECT_NE(captured.indexOf("\033[?62;1;22c"), -1);
}

/*
 * AC-T-11-05: DA2 format should be CSI > 1 ; <Pv> ; 0 c (Pp=1, Pc=0).
 */
TEST_F(UT_Vt102Emulation_Test, TestReportSecondaryAttributes_DA2_Format)
{
    Konsole::Vt102Emulation emu;

    CAPTURE_SEND_DATA(emu, emu.reportSecondaryAttributes())

    ASSERT_FALSE(captured.isEmpty());
    EXPECT_NE(captured.indexOf("\033[>1;"), -1);
    EXPECT_NE(captured.indexOf(";0c"), -1);
}

/*
 * AC-T-11-05: DA2 Pv value = MAJOR*1000 + MINOR*100 + PATCH.
 */
TEST_F(UT_Vt102Emulation_Test, TestReportSecondaryAttributes_DA2_PvValue)
{
    Konsole::Vt102Emulation emu;

    CAPTURE_SEND_DATA(emu, emu.reportSecondaryAttributes())

    ASSERT_FALSE(captured.isEmpty());
    int expectedPv = DEEPIN_TERMINAL_VERSION_MAJOR * 1000
                   + DEEPIN_TERMINAL_VERSION_MINOR * 100
                   + DEEPIN_TERMINAL_VERSION_PATCH;
    QString expected = QString("\033[>1;%1;0c").arg(expectedPv);
    EXPECT_EQ(QString::fromUtf8(captured), expected);
}

/*
 * AC-T-11-02 / AC-T-11-06: XTVERSION DCS frame format.
 * Complete byte sequence: ESC P > | deepin-terminal <version> ESC backslash
 */
TEST_F(UT_Vt102Emulation_Test, TestReportXTVersion_DCSFrame)
{
    Konsole::Vt102Emulation emu;

    CAPTURE_SEND_DATA(emu, emu.reportXTVersion())

    ASSERT_FALSE(captured.isEmpty());
    QString expected = QString("\033P>|deepin-terminal %1\033\\")
                           .arg(DEEPIN_TERMINAL_VERSION_STRING);
    EXPECT_EQ(QString::fromUtf8(captured), expected);
}

/*
 * DCS header ">|" should have no space between it and the data content.
 */
TEST_F(UT_Vt102Emulation_Test, TestReportXTVersion_DCSHeaderNoSpace)
{
    Konsole::Vt102Emulation emu;

    CAPTURE_SEND_DATA(emu, emu.reportXTVersion())

    ASSERT_FALSE(captured.isEmpty());
    EXPECT_NE(captured.indexOf(">|deepin-terminal"), -1);
}

/*
 * AC-T-11-02: XTVERSION product name should be "deepin-terminal".
 */
TEST_F(UT_Vt102Emulation_Test, TestReportXTVersion_ProductName)
{
    Konsole::Vt102Emulation emu;

    CAPTURE_SEND_DATA(emu, emu.reportXTVersion())

    ASSERT_FALSE(captured.isEmpty());
    EXPECT_NE(captured.indexOf("deepin-terminal"), -1);
}

/*
 * Unsupported control strings must not be displayed. The cursor position report
 * (CSI 6 n) tells how many characters were written to the screen.
 */
TEST_F(UT_Vt102Emulation_Test, TestControlString_ContentNotDisplayed)
{
    const QList<QByteArray> strings = {
        "\033P+q4D73\033\\",         // DCS: XTGETTCAP, sent by Neovim on startup
        "\033P$qm\033\\",            // DCS: DECRQSS
        "\033Xtext\033\\",           // SOS
        "\033^text\033\\",           // PM
        "\033_Ga=q;AAAA\r\n\033\\",  // APC, control characters are skipped too
        "\033P" + QByteArray(1000, 'x') + "\033\\",
    };

    for (const QByteArray &string : strings) {
        Konsole::Vt102Emulation emu;
        const QByteArray input = string + "abc\033[6n";

        FEED_AND_CAPTURE(emu, input.constData())

        EXPECT_EQ(captured, QByteArray("\033[1;4R")) << string.constData();
    }
}

/*
 * An unterminated control string is aborted by the next escape sequence,
 * which is processed normally.
 */
TEST_F(UT_Vt102Emulation_Test, TestControlString_AbortedByEscapeSequence)
{
    Konsole::Vt102Emulation emu;

    FEED_AND_CAPTURE(emu, "\033P+q4D73\033[5Cabc\033[6n")

    EXPECT_EQ(captured, QByteArray("\033[1;9R"));
}

/*
 * The 8-bit form of ST ends a control string, the following text is displayed.
 */
TEST_F(UT_Vt102Emulation_Test, TestControlString_EndedByC1StringTerminator)
{
    Konsole::Vt102Emulation emu;

    for (const char *p = "\033P+q4D73"; *p != '\0'; ++p)
        emu.receiveChar(static_cast<wchar_t>(*p));
    emu.receiveChar(0x9C);
    FEED_AND_CAPTURE(emu, "abc\033[6n")

    EXPECT_EQ(captured, QByteArray("\033[1;4R"));
}

/*
 * The 8-bit form of CSI aborts a control string and is processed normally.
 */
TEST_F(UT_Vt102Emulation_Test, TestControlString_AbortedByC1Csi)
{
    Konsole::Vt102Emulation emu;

    for (const char *p = "\033P+q4D73"; *p != '\0'; ++p)
        emu.receiveChar(static_cast<wchar_t>(*p));
    emu.receiveChar(0x9B);
    FEED_AND_CAPTURE(emu, "5Cabc\033[6n")

    EXPECT_EQ(captured, QByteArray("\033[1;9R"));
}

/*
 * A full reset also leaves the control string state.
 */
TEST_F(UT_Vt102Emulation_Test, TestControlString_Reset)
{
    Konsole::Vt102Emulation emu;

    FEED_AND_CAPTURE(emu, "\033P+q4D73")
    EXPECT_TRUE(captured.isEmpty());

    emu.reset();
    {
        FEED_AND_CAPTURE(emu, "abc\033[6n")
        EXPECT_EQ(captured, QByteArray("\033[1;4R"));
    }
}

/*
 * CSI > q request should dispatch to reportXTVersion(), not reportDecodingError().
 */
TEST_F(UT_Vt102Emulation_Test, TestProcessToken_CSIGreaterQ_Dispatches)
{
    Konsole::Vt102Emulation emu;

    FEED_AND_CAPTURE(emu, "\033[>q")

    EXPECT_FALSE(captured.isEmpty());
    EXPECT_NE(captured.indexOf("deepin-terminal"), -1);
}

/*
 * CSI > 0 q request should also dispatch to reportXTVersion().
 */
TEST_F(UT_Vt102Emulation_Test, TestProcessToken_CSIGreater0Q_Dispatches)
{
    Konsole::Vt102Emulation emu;

    FEED_AND_CAPTURE(emu, "\033[>0q")

    EXPECT_FALSE(captured.isEmpty());
    EXPECT_NE(captured.indexOf("deepin-terminal"), -1);
}

#endif // UT_VT102EMULATION_TEST
