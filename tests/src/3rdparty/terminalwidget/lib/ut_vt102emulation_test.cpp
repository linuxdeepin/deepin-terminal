// Copyright (C) 2026 ~ 2026 Uniontech Software Technology Co.,Ltd
// SPDX-FileCopyrightText: 2022 UnionTech Software Technology Co., Ltd.
//
// SPDX-License-Identifier: GPL-3.0-or-later

#include "ut_vt102emulation_test.h"

#include "Vt102Emulation.h"
#include "ScreenWindow.h"
#include "Screen.h"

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

/*
 * Regression tests for the "brew upgrade" display-jump bug.
 *
 * Homebrew redraws a multi-line progress block in place and terminates each
 * refresh with CSI 3 F (CPL, cursor-preceding-line) to return to the block
 * top. If CPL is not implemented, every refresh is emitted one block further
 * down and the screen fills with repeated, jumping rows.
 *
 * The sequence is fed through receiveChar() so the tests cover both levels of
 * the fix: the tokenizer must classify 'E'/'F' as CSI Pn final bytes, and
 * processToken() must perform the cursor move and column reset.
 */

/* Feed a raw byte sequence (including escape sequences) one char at a time,
 * the same way the PTY delivers it to the emulation. */
static void feedRaw(Konsole::Vt102Emulation &emu, const char *seq)
{
    for (const char *p = seq; *p != '\0'; ++p)
        emu.receiveChar(static_cast<wchar_t>(static_cast<unsigned char>(*p)));
}

/*
 * CPL (CSI n F) and CNL (CSI n E) must move the cursor up/down n lines and
 * reset the column to 0. An omitted parameter defaults to 1. The function
 * name is kept for continuity with the original CPL-only test; CNL cases are
 * folded in as additional table entries.
 */
TEST_F(UT_Vt102Emulation_Test, TestCPLMovesCursorUpAndResetsColumn)
{
    struct CursorLineCase {
        const char *name;
        const char *setup;      // moves the cursor to (setupY, setupX)
        const char *sequence;   // CSI E/F under test
        int setupY;
        int setupX;
        int expectedY;
        int expectedX;
    };

    const CursorLineCase cases[] = {
        {"CPL with explicit parameter: CSI 3 F",
         "\n\n\n\rhello", "\033[3F", 3, 5, 0, 0},
        {"CPL with default parameter: CSI F",
         "\n\rhello", "\033[F", 1, 5, 0, 0},
        {"CNL with explicit parameter: CSI 2 E",
         "\rxyz", "\033[2E", 0, 3, 2, 0},
        {"CNL with default parameter: CSI E",
         "\rxyz", "\033[E", 0, 3, 1, 0},
    };

    for (const CursorLineCase &testCase : cases) {
        SCOPED_TRACE(testCase.name);

        Konsole::Vt102Emulation emu;
        Konsole::ScreenWindow *win = emu.createWindow();
        Konsole::Screen *screen = win->screen();

        feedRaw(emu, testCase.setup);
        ASSERT_EQ(screen->getCursorY(), testCase.setupY);
        ASSERT_EQ(screen->getCursorX(), testCase.setupX);

        feedRaw(emu, testCase.sequence);
        EXPECT_EQ(screen->getCursorY(), testCase.expectedY)
            << testCase.sequence << " moved the cursor to the wrong row";
        EXPECT_EQ(screen->getCursorX(), testCase.expectedX)
            << testCase.sequence << " must reset the cursor to column 0";
    }
}

#endif // UT_VT102EMULATION_TEST
