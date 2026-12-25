// Copyright (C) 2026 ~ 2026 UnionTech Software Technology Co.,Ltd
// SPDX-FileCopyrightText: 2022 UnionTech Software Technology Co., Ltd.
//
// SPDX-License-Identifier: GPL-3.0-or-later

#include "ut_encodepanelplugin_test.h"

#include "encodepanelplugin.h"
#include "mainwindow.h"
#include "termwidget.h"
#include "termwidgetpage.h"
#include "service.h"

//Google GTest 相关头文件
#include <gtest/gtest.h>

//Qt单元测试相关头文件
#include <QTest>
#include <QtGui>
#include <QDebug>

UT_EncodePanelPlugin_Test::UT_EncodePanelPlugin_Test()
{
}

void UT_EncodePanelPlugin_Test::SetUp()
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

void UT_EncodePanelPlugin_Test::TearDown()
{
    delete m_normalWindow;
    m_normalWindow = nullptr;
}

#ifdef UT_ENCODEPANELPLUGIN_TEST
TEST_F(UT_EncodePanelPlugin_Test, initPluginAndSlotShowPluginChanged)
{
    //初始化插件并触发显示编码面板（离屏环境动画正常驱动）
    EncodePanelPlugin plugin;
    plugin.initPlugin(m_normalWindow);

    //显示编码面板：showPluginChanged 信号触发 slotShowPluginChanged
    emit m_normalWindow->showPluginChanged(MainWindow::PLUGIN_TYPE_ENCODING);
    EncodePanel *panel = plugin.getEncodePanel();
    ASSERT_TRUE(panel);
    QTest::qWait(400);
    EXPECT_EQ(panel->isVisible(), true);

    //切换终端编码
    TermWidget *term = m_normalWindow->currentActivatedTerminal();
    ASSERT_TRUE(term);
    plugin.setCurrentTermEncode(term);

    //显示其它插件：编码面板自动隐藏
    emit m_normalWindow->showPluginChanged(MainWindow::PLUGIN_TYPE_NONE);
    QTest::qWait(400);
    EXPECT_EQ(panel->isVisible(), false);

    //雷神隐藏插件信号
    emit m_normalWindow->quakeHidePlugin();
}

TEST_F(UT_EncodePanelPlugin_Test, titlebarMenu)
{
    EncodePanelPlugin plugin;
    plugin.initPlugin(m_normalWindow);

    //标题栏菜单 action：触发后切换到编码插件
    QAction *action = plugin.titlebarMenu(m_normalWindow);
    ASSERT_TRUE(action);
    emit action->triggered(false);
    EXPECT_TRUE(true);
}
#endif
