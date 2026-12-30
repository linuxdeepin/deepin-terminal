// Copyright (C) 2026 ~ 2026 Uniontech Software Technology Co.,Ltd
// SPDX-FileCopyrightText: 2022 UnionTech Software Technology Co., Ltd.
//
// SPDX-License-Identifier: GPL-3.0-or-later

#include "ut_pty_test.h"

#include "Pty.h"

#include <QTest>
#include <QByteArray>
#include <QString>
#include <QStringList>
#include <QTimer>
#include <QEventLoop>

#include <gtest/gtest.h>

UT_Pty_Test::UT_Pty_Test()
{
}

void UT_Pty_Test::SetUp()
{
}

void UT_Pty_Test::TearDown()
{
}

#ifdef UT_PTY_TEST

/*
 * Helper: start a Pty with the given program/args/env, capture all output
 * emitted via the receivedData signal, and return the accumulated data.
 *
 * Pty::start() sets setPtyChannels(KPtyProcess::AllChannels), so stdio is
 * bound to the PTY device. The dataReceived() slot (connected in the Pty
 * constructor) reads from pty()->readAll() and emits receivedData.
 */
static QByteArray runPtyAndCapture(Konsole::Pty *pty,
                                   const QString &program,
                                   const QStringList &args,
                                   const QStringList &env)
{
    QByteArray captured;
    QEventLoop loop;

    QObject::connect(pty, &Konsole::Pty::receivedData,
        [&captured, &loop](const char *data, int length, bool) {
            captured.append(data, length);
            loop.quit();
        });

    int ret = pty->start(program, args, env, 0, false);
    if (ret != 0)
        return QByteArray();

    /* Process events until data arrives or a timeout expires. */
    QTimer::singleShot(5000, &loop, &QEventLoop::quit);
    loop.exec();

    /* Give the process time to exit and flush any remaining output. */
    pty->waitForFinished(3000);
    QTest::qWait(200);

    return captured;
}

/*
 * UT-01: Verify that Pty::start() sets TERM_PROGRAM=deepin-terminal
 * in the child process environment.
 */
TEST_F(UT_Pty_Test, TestPtyStart_SetsTermProgram)
{
    Konsole::Pty pty;
    QStringList env;
    env << QStringLiteral("TERM=xterm-256color");

    QByteArray output = runPtyAndCapture(&pty,
        QStringLiteral("/usr/bin/printenv"),
        QStringList() << QStringLiteral("printenv") << QStringLiteral("TERM_PROGRAM"),
        env);

    QString result = QString::fromUtf8(output);
    result.replace(QLatin1String("\r"), QString());
    result.replace(QLatin1String("\n"), QString());

    EXPECT_EQ(result.toStdString(), "deepin-terminal");
}

/*
 * UT-02: Verify that Pty::start() sets TERM_PROGRAM_VERSION to the value
 * of the DEEPIN_TERMINAL_VERSION_STRING compile-time macro.
 */
TEST_F(UT_Pty_Test, TestPtyStart_SetsTermProgramVersion)
{
    Konsole::Pty pty;
    QStringList env;
    env << QStringLiteral("TERM=xterm-256color");

    QByteArray output = runPtyAndCapture(&pty,
        QStringLiteral("/usr/bin/printenv"),
        QStringList() << QStringLiteral("printenv") << QStringLiteral("TERM_PROGRAM_VERSION"),
        env);

    QString result = QString::fromUtf8(output);
    result.replace(QLatin1String("\r"), QString());
    result.replace(QLatin1String("\n"), QString());

    QString expected = QStringLiteral(DEEPIN_TERMINAL_VERSION_STRING);
    EXPECT_EQ(result.toStdString(), expected.toStdString());
}

/*
 * UT-03: Verify that TERM_PROGRAM is consistently set across multiple
 * Pty::start() calls.
 */
TEST_F(UT_Pty_Test, TestPtyStart_TermProgramConsistentAcrossCalls)
{
    QString firstResult;
    QString secondResult;

    {
        Konsole::Pty pty;
        QStringList env;
        env << QStringLiteral("TERM=xterm-256color");

        QByteArray output = runPtyAndCapture(&pty,
            QStringLiteral("/usr/bin/printenv"),
            QStringList() << QStringLiteral("printenv") << QStringLiteral("TERM_PROGRAM"),
            env);

        firstResult = QString::fromUtf8(output);
        firstResult.replace(QLatin1String("\r"), QString());
        firstResult.replace(QLatin1String("\n"), QString());
    }

    {
        Konsole::Pty pty;
        QStringList env;
        env << QStringLiteral("TERM=xterm-256color");

        QByteArray output = runPtyAndCapture(&pty,
            QStringLiteral("/usr/bin/printenv"),
            QStringList() << QStringLiteral("printenv") << QStringLiteral("TERM_PROGRAM"),
            env);

        secondResult = QString::fromUtf8(output);
        secondResult.replace(QLatin1String("\r"), QString());
        secondResult.replace(QLatin1String("\n"), QString());
    }

    EXPECT_EQ(firstResult.toStdString(), "deepin-terminal");
    EXPECT_EQ(secondResult.toStdString(), "deepin-terminal");
    EXPECT_EQ(firstResult, secondResult);
}

/*
 * UT-04: Verify that external preset values of TERM_PROGRAM and
 * TERM_PROGRAM_VERSION are overwritten by Pty::start().
 */
TEST_F(UT_Pty_Test, TestPtyStart_OverwritesExternalPreset)
{
    Konsole::Pty pty;
    QStringList env;
    env << QStringLiteral("TERM=xterm-256color");
    env << QStringLiteral("TERM_PROGRAM=foo");
    env << QStringLiteral("TERM_PROGRAM_VERSION=9.9.9");

    /* Check TERM_PROGRAM is overwritten. */
    QByteArray output1 = runPtyAndCapture(&pty,
        QStringLiteral("/usr/bin/printenv"),
        QStringList() << QStringLiteral("printenv") << QStringLiteral("TERM_PROGRAM"),
        env);

    QString result1 = QString::fromUtf8(output1);
    result1.replace(QLatin1String("\r"), QString());
    result1.replace(QLatin1String("\n"), QString());

    EXPECT_EQ(result1.toStdString(), "deepin-terminal");

    QTest::qWait(100);

    /* Check TERM_PROGRAM_VERSION is overwritten. */
    Konsole::Pty pty2;
    QByteArray output2 = runPtyAndCapture(&pty2,
        QStringLiteral("/usr/bin/printenv"),
        QStringList() << QStringLiteral("printenv") << QStringLiteral("TERM_PROGRAM_VERSION"),
        env);

    QString result2 = QString::fromUtf8(output2);
    result2.replace(QLatin1String("\r"), QString());
    result2.replace(QLatin1String("\n"), QString());

    QString expected = QStringLiteral(DEEPIN_TERMINAL_VERSION_STRING);
    EXPECT_EQ(result2.toStdString(), expected.toStdString());
    EXPECT_NE(result2.toStdString(), "9.9.9");
}

#endif // UT_PTY_TEST
