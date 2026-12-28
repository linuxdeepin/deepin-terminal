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

#endif // UT_VT102EMULATION_TEST
