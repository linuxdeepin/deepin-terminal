// Copyright (C) 2026 ~ 2026 UnionTech Software Technology Co.,Ltd
// SPDX-FileCopyrightText: 2022 UnionTech Software Technology Co., Ltd.
//
// SPDX-License-Identifier: GPL-3.0-or-later

#include "ut_eventlogutils_test.h"

#include "eventlogutils.h"

//Google GTest 相关头文件
#include <gtest/gtest.h>

//Qt单元测试相关头文件
#include <QTest>
#include <QJsonObject>
#include <QDebug>

UT_EventLogUtils_Test::UT_EventLogUtils_Test()
{
}

void UT_EventLogUtils_Test::SetUp()
{
}

void UT_EventLogUtils_Test::TearDown()
{
}

#ifdef UT_EVENTLOGUTILS_TEST
TEST_F(UT_EventLogUtils_Test, getSingletonInstance)
{
    //单例实例化，两次获取应为同一实例（离屏环境下同样可用，不依赖图形服务）
    EventLogUtils &first = EventLogUtils::get();
    EventLogUtils &second = EventLogUtils::get();

    EXPECT_EQ(&first, &second);
}

TEST_F(UT_EventLogUtils_Test, writeLogs)
{
    //写日志：lib 未加载时（writeEventLog 为空）走告警分支，不应崩溃
    EventLogUtils &utils = EventLogUtils::get();
    QJsonObject data;
    data["type"] = "ut_test_event";
    data["content"] = "offscreen unit test";

    utils.writeLogs(data);
    EXPECT_TRUE(true);
}
#endif
