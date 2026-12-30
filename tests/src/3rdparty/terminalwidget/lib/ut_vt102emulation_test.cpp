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
 * Helper: capture osc52ClipboardRequest signal
 */
#define CAPTURE_OSC52(emu, feed_code)     char capturedTarget = 0;     QString capturedData;     bool osc52Received = false;     {         QMetaObject::Connection conn =             QObject::connect(&(emu), &Konsole::Emulation::osc52ClipboardRequest,                 [&capturedTarget, &capturedData, &osc52Received](char target, const QString &data) {                     capturedTarget = target;                     capturedData = data;                     osc52Received = true;                 });         feed_code;         QObject::disconnect(conn);     }

/*
 * Helper: feed a string to Vt102Emulation
 */
#define FEED_STRING(emu, str)     for (const char *p = (str); *p != '\0'; ++p)         (emu).receiveChar(static_cast<wchar_t>(*p));

/*
 * AC-T-01-11: BEL-terminated OSC 52 sequence should correctly terminate and emit signal.
 */
TEST_F(UT_Vt102Emulation_Test, OSC52_BEL_Terminator_EmitsSignal)
{
    Konsole::Vt102Emulation emu;
    // ESC ] 5 2 ; c ; <base64> BEL
    // base64 of "Hello" = "SGVsbG8="
    const char *seq = "\033]52;c;SGVsbG8=\a";
    CAPTURE_OSC52(emu, FEED_STRING(emu, seq))
    EXPECT_TRUE(osc52Received);
    EXPECT_EQ(capturedTarget, 'c');
    EXPECT_EQ(capturedData, QString("SGVsbG8="));
}

/*
 * AC-T-01-10: ST-terminated OSC 52 sequence (ESC \) should correctly terminate and emit signal.
 */
TEST_F(UT_Vt102Emulation_Test, OSC52_ST_Terminator_EmitsSignal)
{
    Konsole::Vt102Emulation emu;
    // ESC ] 5 2 ; c ; <base64> ESC backslash
    const char *seq = "\033]52;c;SGVsbG8=\033\\";
    CAPTURE_OSC52(emu, FEED_STRING(emu, seq))
    EXPECT_TRUE(osc52Received);
    EXPECT_EQ(capturedTarget, 'c');
    EXPECT_EQ(capturedData, QString("SGVsbG8="));
}

/*
 * AC-T-01-14: ESC followed by non-backslash character should NOT be treated as ST terminator.
 * The OSC52 sequence is abandoned (incomplete), and a new OSC52 can start afterwards.
 * This test verifies no signal is emitted for the abandoned first sequence.
 */
TEST_F(UT_Vt102Emulation_Test, OSC52_ESC_NonBackslash_NotTerminated)
{
    Konsole::Vt102Emulation emu;
    // ESC ] 5 2 ; c ; <base64> ESC <non-backslash char>
    // ESC followed by 'x' should not be treated as ST, and the sequence is abandoned.
    // No signal should be emitted for the first (incomplete) sequence.
    const char *seq = "\033]52;c;SGVsbG8=\033x";
    CAPTURE_OSC52(emu, FEED_STRING(emu, seq))
    // No signal should be emitted - ESC+x is not ST, so the sequence is abandoned
    EXPECT_FALSE(osc52Received);
}

/*
 * AC-T-01-13: Incomplete OSC 52 sequence (no terminator) should not emit signal.
 * After feeding incomplete sequence, terminal should recover.
 */
TEST_F(UT_Vt102Emulation_Test, OSC52_IncompleteSequence_NoSignal)
{
    Konsole::Vt102Emulation emu;
    // ESC ] 5 2 ; c ; <base64> without any terminator
    const char *seq = "\033]52;c;SGVsbG8=";
    CAPTURE_OSC52(emu, FEED_STRING(emu, seq))
    EXPECT_FALSE(osc52Received);
}

/*
 * AC-T-01-06: New OSC 52 sequence starting when old one is incomplete should reset state.
 */
TEST_F(UT_Vt102Emulation_Test, OSC52_NewSequenceResetsIncomplete)
{
    Konsole::Vt102Emulation emu;
    // Start first OSC52 without terminator
    const char *seq1 = "\033]52;c;AAAA";
    FEED_STRING(emu, seq1)
    // Now start a new complete OSC52 with BEL terminator
    const char *seq2 = "\033]52;c;SGVsbG8=\a";
    CAPTURE_OSC52(emu, FEED_STRING(emu, seq2))
    EXPECT_TRUE(osc52Received);
    EXPECT_EQ(capturedData, QString("SGVsbG8="));
}

/*
 * AC-T-01-10: Multi-block ST-terminated OSC 52 sequence should work correctly.
 * This tests that chunk boundary does not lose ST detection.
 */
TEST_F(UT_Vt102Emulation_Test, OSC52_MultiBlock_ST_Terminator)
{
    Konsole::Vt102Emulation emu;
    // Build a large base64 string that will trigger chunk processing
    // MAX_TOKEN_LENGTH = 256, chunk triggers at ~156 chars
    // We need more than 156 chars of base64 data
    QString largeBase64;
    for (int i = 0; i < 200; ++i)
        largeBase64 += 'A';

    // Build sequence: ESC ] 5 2 ; c ; <200 A's> ESC backslash
    QByteArray seq;
    seq.append("\033]52;c;");
    seq.append(largeBase64.toLatin1());
    seq.append("\033\\");

    CAPTURE_OSC52(emu, for (char c : seq) emu.receiveChar(static_cast<wchar_t>(c)))
    EXPECT_TRUE(osc52Received);
    EXPECT_EQ(capturedTarget, 'c');
    // Data should contain the 200 A's (7-char header skipped on first chunk)
    EXPECT_EQ(capturedData.length(), 200);
}

/*
 * AC-T-01-06: Buffer overflow should not crash and should reset state.
 */
TEST_F(UT_Vt102Emulation_Test, OSC52_BufferOverflow_NoCrash)
{
    Konsole::Vt102Emulation emu;
    // Feed a huge amount of data to trigger buffer overflow
    // MAX_OSC52_BUFFER is ~1.4 MiB, so we need to feed more than that
    // This test just verifies no crash
    const char *header = "\033]52;c;";
    FEED_STRING(emu, header)
    // Feed 1.5 MiB of 'A' characters
    for (int i = 0; i < 1600000; ++i)
        emu.receiveChar(L'A');
    // Feed terminator
    emu.receiveChar(L'\a');
    // If we didn't crash, test passes
    SUCCEED();
}


#endif // UT_VT102EMULATION_TEST
