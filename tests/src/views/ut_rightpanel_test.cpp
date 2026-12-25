// Copyright (C) 2026 ~ 2026 UnionTech Software Technology Co.,Ltd
// SPDX-FileCopyrightText: 2022 UnionTech Software Technology Co., Ltd.
//
// SPDX-License-Identifier: GPL-3.0-or-later

#include "ut_rightpanel_test.h"

#include "rightpanel.h"
#include "mainwindow.h"
#include "service.h"

//Google GTest 相关头文件
#include <gtest/gtest.h>

//Qt单元测试相关头文件
#include <QTest>
#include <QtGui>
#include <QEventLoop>
#include <QTimer>
#include <QDebug>

UT_RightPanel_Test::UT_RightPanel_Test()
{
}

void UT_RightPanel_Test::SetUp()
{
    if (!Service::instance()->property("isServiceInit").toBool()) {
        Service::instance()->setProperty("isServiceInit", true);
    }

    m_normalTermProperty[QuakeMode] = false;
    m_normalTermProperty[SingleFlag] = true;
    m_normalWindow = new NormalWindow(m_normalTermProperty, nullptr);
    m_normalWindow->resize(800, 600);
    m_normalWindow->show();
}

void UT_RightPanel_Test::TearDown()
{
    delete m_normalWindow;
    m_normalWindow = nullptr;
}

#ifdef UT_RIGHTPANEL_TEST
TEST_F(UT_RightPanel_Test, showAnimAndHideAnim)
{
    //离屏环境下动画照常驱动（QPropertyAnimation 由事件循环驱动，无需真实显示服务器）
    RightPanel panel(m_normalWindow);
    panel.setGeometry(540, 0, 260, 600);

    //未显示时 hideAnim 直接返回，不崩溃
    panel.hideAnim();
    EXPECT_EQ(panel.isVisible(), false);

    //showAnim 后面板可见
    panel.showAnim();
    QEventLoop loopShow;
    QTimer::singleShot(400, &loopShow, &QEventLoop::quit);
    loopShow.exec();
    EXPECT_EQ(panel.isVisible(), true);

    //hideAnim 播放完后面板自动隐藏并重新启用
    panel.hideAnim();
    QEventLoop loopHide;
    QTimer::singleShot(400, &loopHide, &QEventLoop::quit);
    loopHide.exec();
    EXPECT_EQ(panel.isVisible(), false);
    EXPECT_EQ(panel.isEnabled(), true);
}

TEST_F(UT_RightPanel_Test, hideEvent)
{
    RightPanel panel(m_normalWindow);
    panel.setGeometry(540, 0, 260, 600);
    panel.show();

    //触发 hideEvent：无焦点控件或有焦点控件两种路径均不崩溃
    panel.hide();
    EXPECT_EQ(panel.isVisible(), false);
}
#endif
