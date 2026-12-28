// Copyright (C) 2026 ~ 2026 Uniontech Software Technology Co.,Ltd
// SPDX-FileCopyrightText: 2022 UnionTech Software Technology Co., Ltd.
//
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef UT_VT102EMULATION_TEST_H
#define UT_VT102EMULATION_TEST_H

#include "ut_defines.h"

#include <gtest/gtest.h>

class UT_Vt102Emulation_Test : public ::testing::Test
{
public:
    UT_Vt102Emulation_Test();

public:
    virtual void SetUp();
    virtual void TearDown();
};

#endif // UT_VT102EMULATION_TEST_H
