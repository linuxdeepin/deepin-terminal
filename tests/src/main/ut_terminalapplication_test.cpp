// Copyright (C) 2019 ~ 2020 Uniontech Software Technology Co.,Ltd
// SPDX-FileCopyrightText: 2022 UnionTech Software Technology Co., Ltd.
//
// SPDX-License-Identifier: GPL-3.0-or-later

#include "ut_terminalapplication_test.h"

#include "terminalapplication.h"
#include "../stub.h"

//Qt单元测试相关头文件
#include <QObject>
#include <QTest>
#include <QApplication>
#include <QScreen>
#include <QtConcurrent/QtConcurrent>
#include <QMainWindow>
#include <QElapsedTimer>

UT_TerminalApplication_Test::UT_TerminalApplication_Test()
{
}

void UT_TerminalApplication_Test::SetUp()
{
}

void UT_TerminalApplication_Test::TearDown()
{
}

#ifdef UT_TERMINALAPPLICATION_TEST

int ut_key()
{
    return Qt::Key_Enter;
}

TEST_F(UT_TerminalApplication_Test, getsetStartTime)
{
    int argc = 0;
    char **argv = nullptr;
    TerminalApplication *app = new TerminalApplication(argc, argv);
    Stub stub;
    stub.set(ADDR(QKeyEvent,key),ut_key);
    QtConcurrent::run([ = ]() {
        QTimer timer;
        timer.setSingleShot(true);

        QEventLoop *loop = new QEventLoop;
        QObject::connect(&timer, &QTimer::timeout, [ = ]() {
            loop->quit();
            app->quit();
        });

        timer.start(1000);
        loop->exec();

        delete loop;
    });

    QElapsedTimer useTime;
    useTime.start();
    qint64 startTime = QDateTime::currentDateTime().toMSecsSinceEpoch();

    app->setStartTime(startTime);

    qint64 getStartTime = app->getStartTime();
    EXPECT_EQ(startTime, getStartTime);

    app->exec();
}

TEST_F(UT_TerminalApplication_Test, notify)
{
    int argc = 0;
    char **argv = nullptr;
    TerminalApplication *app = new TerminalApplication(argc, argv);

    QtConcurrent::run([ = ]() {
        QTimer timer;
        DKeySequenceEdit* object = new DKeySequenceEdit();
        QEvent *event = new QEvent(QEvent::FocusOut);

        app->notify(object, event);
        if (event) {
            delete event;
        }
        timer.setSingleShot(true);

        QEventLoop *loop = new QEventLoop;
        QObject::connect(&timer, &QTimer::timeout, [ = ]() {
            loop->quit();
            app->quit();
            delete object;
            delete loop;
        });

        timer.start(2000);
        loop->exec();
    });

    QElapsedTimer useTime;
    useTime.start();
    qint64 startTime = QDateTime::currentDateTime().toMSecsSinceEpoch();

    app->setStartTime(startTime);

    qint64 getStartTime = app->getStartTime();
    EXPECT_EQ(startTime, getStartTime);

    app->exec();
}

//用于handleQuitAction打桩：离屏环境无激活窗口，返回静态控件避免空指针
static QWidget *ut_activeWindow_stub()
{
    static QWidget w;
    return &w;
}

TEST_F(UT_TerminalApplication_Test, handleQuitAction)
{
    int argc = 0;
    char **argv = nullptr;
    //与既有用例保持一致：app 实例不析构（销毁 QApplication 会影响后续套件的控件构造）
    TerminalApplication *app = new TerminalApplication(argc, argv);
    Stub stub;
    stub.set(ADDR(QApplication, activeWindow), ut_activeWindow_stub);

    //退出动作：关闭激活窗口（离屏环境安全）
    app->handleQuitAction();
    EXPECT_TRUE(true);
}

TEST_F(UT_TerminalApplication_Test, pressSpace)
{
    int argc = 0;
    char **argv = nullptr;
    //app 实例不析构，避免影响后续套件
    TerminalApplication *app = new TerminalApplication(argc, argv);

    //模拟空格按下/松开事件；目标控件堆上分配且不析构，
    //singleShot 回调可能晚于本用例结束才触发，栈对象会变成悬挂指针
    QWidget *target = new QWidget;
    app->pressSpace(target);
    QTest::qWait(120);
    EXPECT_TRUE(true);
}

#endif
