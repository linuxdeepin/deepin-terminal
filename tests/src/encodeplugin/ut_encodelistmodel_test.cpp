// Copyright (C) 2026 ~ 2026 UnionTech Software Technology Co.,Ltd
// SPDX-FileCopyrightText: 2022 UnionTech Software Technology Co., Ltd.
//
// SPDX-License-Identifier: GPL-3.0-or-later

#include "ut_encodelistmodel_test.h"

#include "encodelistmodel.h"

//Google GTest 相关头文件
#include <gtest/gtest.h>

//Qt单元测试相关头文件
#include <QTest>
#include <QDebug>

UT_EncodeListModel_Test::UT_EncodeListModel_Test()
{
}

void UT_EncodeListModel_Test::SetUp()
{
}

void UT_EncodeListModel_Test::TearDown()
{
}

#ifdef UT_ENCODELISTMODEL_TEST
TEST_F(UT_EncodeListModel_Test, modelConstructAndRowCount)
{
    //构造时会初始化编码数据，rowCount 返回数据条数（纯数据模型，不依赖图形环境）
    EncodeListModel model;

    EXPECT_GT(model.rowCount(QModelIndex()), 0);
    //模型自身行数与 listData 长度一致
    EXPECT_EQ(model.rowCount(QModelIndex()), static_cast<int>(model.listData().count()));
}

TEST_F(UT_EncodeListModel_Test, listDataContainsCommonEncodes)
{
    EncodeListModel model;

    QList<QByteArray> dataList = model.listData();
    //常用的编码格式必须存在
    EXPECT_TRUE(dataList.contains(QByteArray("UTF-8")));
    EXPECT_TRUE(dataList.contains(QByteArray("GB18030")));
    EXPECT_TRUE(dataList.contains(QByteArray("GBK")));
}

TEST_F(UT_EncodeListModel_Test, dataReturnEncodeName)
{
    EncodeListModel model;

    QList<QByteArray> dataList = model.listData();
    ASSERT_GT(dataList.count(), 0);

    //模型内部数据不经过 QStandardItemModel 根节点，直接按行号构造索引取数
    QModelIndex firstIndex(static_cast<int>(dataList.count()) - 1, 0, nullptr, nullptr);
    QVariant lastData = model.data(firstIndex, Qt::DisplayRole);
    EXPECT_EQ(lastData.toString(), QString(dataList.last()));

    QModelIndex lastIndex(0, 0, nullptr, nullptr);
    QVariant firstData = model.data(lastIndex, Qt::DisplayRole);
    EXPECT_EQ(firstData.toString(), QString(dataList.first()));
}
#endif
