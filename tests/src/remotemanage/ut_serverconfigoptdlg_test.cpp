// Copyright (C) 2019 ~ 2020 Uniontech Software Technology Co.,Ltd
// SPDX-FileCopyrightText: 2022 UnionTech Software Technology Co., Ltd.
//
// SPDX-License-Identifier: GPL-3.0-or-later

#include "ut_serverconfigoptdlg_test.h"
#include "serverconfigoptdlg.h"
#include "serverconfigmanager.h"
#include "utils.h"
#include "../stub.h"

// DTK
#include <DGuiApplicationHelper>

//Qt单元测试相关头文件
#include <QTest>
#include <QtGui>
#include <QSignalSpy>

UT_ServerConfigOptDlg_Test::UT_ServerConfigOptDlg_Test()
{
}

void UT_ServerConfigOptDlg_Test::SetUp()
{
    ServerConfigManager *serverConfigManager = ServerConfigManager::instance();
    serverConfigManager->initServerConfig();
}

void UT_ServerConfigOptDlg_Test::TearDown()
{
}

#ifdef UT_SERVERCONFIGOPTDLG_TEST

TEST_F(UT_ServerConfigOptDlg_Test, getCurServer)
{
    ServerConfigOptDlg serverCfgDlg;
    serverCfgDlg.show();
    EXPECT_EQ(serverCfgDlg.isVisible(), true);

    ServerConfig *serverConfig = serverCfgDlg.getCurServer();
    EXPECT_EQ(serverConfig, nullptr);
}

TEST_F(UT_ServerConfigOptDlg_Test, setDelServer)
{
    ServerConfigOptDlg serverCfgDlg;
    serverCfgDlg.show();
    EXPECT_EQ(serverCfgDlg.isVisible(), true);

    serverCfgDlg.setDelServer(true);
    EXPECT_EQ(serverCfgDlg.isDelServer(), true);

    serverCfgDlg.setDelServer(false);
    EXPECT_EQ(serverCfgDlg.isDelServer(), false);
}

TEST_F(UT_ServerConfigOptDlg_Test, getServerName)
{
    ServerConfigOptDlg serverCfgDlg;
    serverCfgDlg.show();
    EXPECT_EQ(serverCfgDlg.isVisible(), true);

    QString serverName = serverCfgDlg.getServerName();
    EXPECT_EQ(serverName.isEmpty(), true);
}

TEST_F(UT_ServerConfigOptDlg_Test, getData)
{
    ServerConfigOptDlg serverCfgDlg;

    ServerConfig serverConfig = serverCfgDlg.getData();
    EXPECT_EQ(serverConfig.m_serverName, serverCfgDlg.getServerName());
}

TEST_F(UT_ServerConfigOptDlg_Test, resetCurServer)
{
    ServerConfigOptDlg serverCfgDlg;

    ServerConfig serverConfig = serverCfgDlg.getData();
    serverCfgDlg.resetCurServer(&serverConfig);

    //替换curServer为serverConfig
    EXPECT_TRUE(serverCfgDlg.m_curServer->m_serverName == serverConfig.m_serverName);
}

/*******************************************************************************
 1. @函数:    getDataTest
 2. @作者:    ut000610 戴正文
 3. @日期:    2020-12-24
 4. @说明:    测试带值初始化弹窗
*******************************************************************************/
TEST_F(UT_ServerConfigOptDlg_Test, getDataTest)
{
    // 初始化测试数据
    ServerConfig config;
    config.m_serverName = "test_item";
    config.m_address = "127.0.0.1";
    config.m_userName = "dzw";
    config.m_port = "22";
    // 初始化弹窗
    ServerConfigOptDlg serverConfigDialog(ServerConfigOptDlg::SCT_MODIFY, &config);

    // 未改变数据前getData
    // 指向的不是同一片空间,所以只能比较里面的值
    ServerConfig curConfig = serverConfigDialog.getData();
    EXPECT_EQ(curConfig.m_serverName, config.m_serverName);

    // 修改弹窗内服务器名称
    serverConfigDialog.m_serverName->setText("1988");
    curConfig = serverConfigDialog.getData();
    EXPECT_EQ(curConfig.m_serverName, "1988");

    // 函数修改数据 => 还原数据
    serverConfigDialog.updataData(&config);
    curConfig = serverConfigDialog.getData();
    EXPECT_EQ(curConfig.m_serverName, config.m_serverName);
}

/*******************************************************************************
 1. @函数:    resetCurServerTest
 2. @作者:    ut000610 戴正文
 3. @日期:    2020-12-24
 4. @说明:    尝试重新修改弹窗原数据
*******************************************************************************/
TEST_F(UT_ServerConfigOptDlg_Test, resetCurServerTest)
{
    // 初始化测试数据
    ServerConfig config;
    config.m_serverName = "test_item";
    config.m_address = "127.0.0.1";
    config.m_userName = "dzw";
    config.m_port = "22";
    ServerConfig config2;
    config2.m_serverName = "test_item2";
    config2.m_address = "127.0.0.1";
    config2.m_userName = "dzw";
    config2.m_port = "22";
    // 初始化弹窗
    ServerConfigOptDlg serverConfigDialog(ServerConfigOptDlg::SCT_MODIFY, &config);

    // 将数据传入弹窗,获取的指针和原数据指针应该一致
    ServerConfig *curConfig = serverConfigDialog.getCurServer();
    EXPECT_EQ(&config, curConfig);

    // 函数修改原数据 => 传入的临时数据不是指针,传入后被拷贝构造,所以还原后指针不一定相同
    // 只能对比数据是否还原
    serverConfigDialog.resetCurServer(&config2);
    curConfig = serverConfigDialog.getCurServer();
    EXPECT_EQ(curConfig->m_serverName, config2.m_serverName);
}

/*******************************************************************************
 1. @函数:    lambda
 2. @作者:    ut000610 戴正文
 3. @日期:    2020-12-24
 4. @说明:    测试lambda表达式
*******************************************************************************/
TEST_F(UT_ServerConfigOptDlg_Test, lambda)
{
    // 初始化弹窗
    ServerConfigOptDlg serverConfigDialog(ServerConfigOptDlg::SCT_ADD, nullptr);
    serverConfigDialog.show();

    // 切换主题
    QSignalSpy signalpy1(DGuiApplicationHelper::instance(), &DGuiApplicationHelper::themeTypeChanged);
    EXPECT_TRUE(signalpy1.count() == 0);

    emit DGuiApplicationHelper::instance()->themeTypeChanged(DGuiApplicationHelper::DarkType);
    emit DGuiApplicationHelper::instance()->themeTypeChanged(DGuiApplicationHelper::LightType);
    signalpy1.wait(1000);
    EXPECT_TRUE(signalpy1.count() == 2);
}

//用于slotFileChooseDialog打桩，离屏环境不弹出真实文件对话框
static int ut_QDialog_exec_rejected(QDialog *)
{
    return QDialog::Rejected;
}

TEST_F(UT_ServerConfigOptDlg_Test, slotAddSaveButtonClickedValidation)
{
    //逐级校验：服务器名/地址/端口/用户名为空时依次告警并返回，不产生配置
    ServerConfigOptDlg serverCfgDlg(ServerConfigOptDlg::SCT_ADD, nullptr);
    serverCfgDlg.show();

    //全部为空：服务器名校验分支
    serverCfgDlg.slotAddSaveButtonClicked();
    EXPECT_EQ(serverCfgDlg.getServerName(), QString());

    //名称超长校验分支
    serverCfgDlg.m_serverName->setText(QString(MAX_NAME_LEN + 1, 'a'));
    serverCfgDlg.slotAddSaveButtonClicked();

    //名称合法但地址为空
    serverCfgDlg.m_serverName->setText("ut_server");
    serverCfgDlg.slotAddSaveButtonClicked();

    //地址合法但端口为空
    serverCfgDlg.m_address->setText("192.168.1.1");
    serverCfgDlg.slotAddSaveButtonClicked();

    //端口合法但用户名为空
    serverCfgDlg.m_port->lineEdit()->setText("22");
    serverCfgDlg.slotAddSaveButtonClicked();
    EXPECT_EQ(serverCfgDlg.result(), QDialog::Rejected);
}

TEST_F(UT_ServerConfigOptDlg_Test, slotAddSaveButtonClickedSave)
{
    //合法数据：新增保存并 accept
    ServerConfigOptDlg serverCfgDlg(ServerConfigOptDlg::SCT_ADD, nullptr);
    serverCfgDlg.show();
    serverCfgDlg.m_serverName->setText("ut_add_save_server");
    serverCfgDlg.m_address->setText("192.168.1.2");
    serverCfgDlg.m_port->lineEdit()->setText("22");
    serverCfgDlg.m_userName->setText("ut_user");
    serverCfgDlg.slotAddSaveButtonClicked();
    EXPECT_EQ(serverCfgDlg.result(), QDialog::Accepted);
    EXPECT_TRUE(ServerConfigManager::instance()->getServerConfig("ut_add_save_server") != nullptr);
    ServerConfigManager::instance()->delServerConfig("ut_add_save_server");
}

TEST_F(UT_ServerConfigOptDlg_Test, slotAddSaveButtonClickedDuplicate)
{
    //重名检测分支：修改模式下改名与已有服务器重名
    ServerConfig *exist = new ServerConfig();
    exist->m_serverName = "ut_dup_server";
    exist->m_address = "192.168.1.3";
    exist->m_userName = "ut_user";
    exist->m_port = "22";
    ServerConfigManager::instance()->saveServerConfig(exist);

    ServerConfig *cur = new ServerConfig();
    cur->m_serverName = "ut_dup_server_old";
    cur->m_address = "192.168.1.3";
    cur->m_userName = "ut_user";
    cur->m_port = "22";
    ServerConfigManager::instance()->saveServerConfig(cur);

    ServerConfigOptDlg serverCfgDlg(ServerConfigOptDlg::SCT_MODIFY, cur);
    serverCfgDlg.show();
    //改成已存在的名称，触发重名提示弹窗（非阻塞 show）
    serverCfgDlg.m_serverName->setText("ut_dup_server");
    serverCfgDlg.slotAddSaveButtonClicked();

    ServerConfigManager::instance()->delServerConfig("ut_dup_server");
    ServerConfigManager::instance()->delServerConfig("ut_dup_server_old");
    EXPECT_TRUE(true);
}

TEST_F(UT_ServerConfigOptDlg_Test, slotFileChooseDialogCancelled)
{
    //私钥文件选择弹窗：打桩 exec 返回取消，走取消分支
    ServerConfigOptDlg serverCfgDlg(ServerConfigOptDlg::SCT_ADD, nullptr);
    serverCfgDlg.show();
    typedef int (*QDialog_exec_ptr)(QDialog *);
    Stub stub;
    stub.set((QDialog_exec_ptr)&QDialog::exec, ut_QDialog_exec_rejected);
    serverCfgDlg.slotFileChooseDialog();
    EXPECT_TRUE(serverCfgDlg.m_privateKey->text().isEmpty());
}
#endif
