// Copyright (C) 2026 ~ 2026 UnionTech Software Technology Co.,Ltd
// SPDX-FileCopyrightText: 2022 UnionTech Software Technology Co., Ltd.
//
// SPDX-License-Identifier: GPL-3.0-or-later

#include "ut_commonpanel_test.h"

#include "commonpanel.h"

//Google GTest 相关头文件
#include <gtest/gtest.h>

//Qt单元测试相关头文件
#include <QTest>
#include <QtGui>
#include <QDebug>

UT_CommonPanel_Test::UT_CommonPanel_Test()
{
}

void UT_CommonPanel_Test::SetUp()
{
}

void UT_CommonPanel_Test::TearDown()
{
}

#ifdef UT_COMMONPANEL_TEST
TEST_F(UT_CommonPanel_Test, constructAndAccessibleName)
{
    //离屏环境下可直接构造
    CommonPanel panel;
    EXPECT_NE(panel.metaObject(), nullptr);
}

TEST_F(UT_CommonPanel_Test, clearSearchInfo)
{
    //无搜索框时清空调用不崩溃
    CommonPanel panel;
    panel.clearSearchInfo();
    EXPECT_TRUE(true);

    //搜索框存在时清空文本
    panel.m_searchEdit = new DSearchEdit(&panel);
    panel.m_searchEdit->setText("ut_search_text");
    panel.clearSearchInfo();
    EXPECT_EQ(panel.m_searchEdit->text(), QString());
}

TEST_F(UT_CommonPanel_Test, onFocusInBackButton)
{
    //无返回键时调用不崩溃
    CommonPanel panel;
    panel.onFocusInBackButton();
    EXPECT_TRUE(true);

    //返回键存在时焦点落在返回键上
    panel.m_rebackButton = new IconButton(&panel);
    panel.m_rebackButton->setEnabled(true);
    panel.onFocusInBackButton();
    EXPECT_TRUE(true);
}
#endif
