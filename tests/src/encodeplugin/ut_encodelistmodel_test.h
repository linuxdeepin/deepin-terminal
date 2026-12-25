// Copyright (C) 2026 ~ 2026 UnionTech Software Technology Co.,Ltd
// SPDX-FileCopyrightText: 2022 UnionTech Software Technology Co., Ltd.
//
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef UT_EncodeListModel_Test_H
#define UT_EncodeListModel_Test_H
#include "ut_defines.h"


#include <gtest/gtest.h>

class UT_EncodeListModel_Test : public ::testing::Test
{
public:
    UT_EncodeListModel_Test();

public:
    //这里的几个函数都会自动调用

    //用于做一些初始化操作
    virtual void SetUp();

    //用于做一些清理操作
    virtual void TearDown();
};

#endif // UT_EncodeListModel_Test_H
