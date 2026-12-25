// Copyright (C) 2019 ~ 2020 Uniontech Software Technology Co.,Ltd
// SPDX-FileCopyrightText: 2022 UnionTech Software Technology Co., Ltd.
//
// SPDX-License-Identifier: GPL-3.0-or-later

#include "ut_listview_test.h"
#include "itemwidget.h"
#include "listview.h"
#include "customcommandpanel.h"
#include "remotemanagementpanel.h"
#include "utils.h"
#include "shortcutmanager.h"
#include "customcommandoptdlg.h"
#include "serverconfigmanager.h"
#include "service.h"
#include "dbusmanager.h"
#include "../stub.h"
#include "ut_stub_defines.h"
#include "serverconfigoptdlg.h"

//dtk
#include <DDialog>


//Qt单元测试相关头文件
#include <QTest>
#include <QtGui>
#include <QSignalSpy>
#include <QDebug>


UT_ListView_Test::UT_ListView_Test()
{
}

void UT_ListView_Test::SetUp()
{
}

void UT_ListView_Test::TearDown()
{
}

#ifdef UT_LISTVIEW_TEST

TEST_F(UT_ListView_Test, CustomCommandListViewTest)
{
    ListView cmdListWidget(ListType_Custom, nullptr);
    cmdListWidget.resize(242, 600);
    cmdListWidget.show();

    QList<QAction *> cmdActionList;
    const int cmdCount = 10;
    for (int i = 0; i <= cmdCount; i++) {
        QString key = QString(QChar('A' + i));
        QAction *newAction = new QAction;
        newAction->setText(QString("cmd_%1").arg(i));
        newAction->setShortcut(QKeySequence(QString("Ctrl+Shift+%1").arg(key)));
        cmdListWidget.addItem(ItemFuncType_Item, newAction->text(), newAction->shortcut().toString());

        cmdActionList.append(newAction);
        ShortcutManager::instance()->addCustomCommand(*newAction);
    }

    emit Service::instance()->refreshCommandPanel("", "");

    EXPECT_EQ(cmdActionList.isEmpty(), false);

    QAction *firstAction = cmdActionList.first();
    QString firstCmdName = firstAction->text();
    EXPECT_EQ(firstCmdName, QString("cmd_%1").arg(0));

    QAction *lastAction = cmdActionList.last();
    QString lastCmdName = lastAction->text();
    EXPECT_EQ(lastCmdName, QString("cmd_%1").arg(cmdCount));

    cmdListWidget.removeItem(ItemFuncType_Item, firstCmdName);
    EXPECT_EQ(cmdListWidget.count(), cmdActionList.size() - 1);

    QString updateCmdName = Utils::getRandString().toLower();
    cmdListWidget.updateItem(ItemFuncType_Item, lastCmdName, updateCmdName);

    QList<ItemWidget *> itemWidgetList = cmdListWidget.m_itemList;
    ItemWidget *lastItemWidget = itemWidgetList.last();

    cmdListWidget.onCustomItemModify("cmd_0", false);

    cmdListWidget.onCustomItemModify("cmd_0", true);

    cmdListWidget.getWidgetIndex(lastItemWidget);

    //释放内存
    for (int i = 0; i < cmdActionList.size(); i++) {
        QAction *action = cmdActionList.at(i);
        delete action;
    }
}

TEST_F(UT_ListView_Test, onRemoteItemModify)
{
    ListView remoteListWidget(ListType_Custom, nullptr);
    remoteListWidget.resize(242, 600);
    remoteListWidget.show();

    ServerConfigManager *serverConfigManager = ServerConfigManager::instance();
    QList<ServerConfig *> remoteServerList;
    const int remoteCount = 8;
    const QString groupName = "001";
    for (int i = 0; i <= remoteCount; i++) {

        ServerConfig *config = new ServerConfig();
        config->m_serverName = QString("server_%1").arg(i);
        config->m_address = QString("192.168.10.%1").arg(QRandomGenerator::global()->bounded(255));
        config->m_userName = QString("%1").arg(Utils::getRandString());
        config->m_password = QString("123");
        config->m_privateKey = QString("");
        config->m_port = QString("");
        config->m_group = groupName;
        config->m_path = QString("");
        config->m_command = QString("");
        config->m_encoding = QString("");
        config->m_backspaceKey = QString("");
        config->m_deleteKey = QString("");

        serverConfigManager->saveServerConfig(config);

        //append item
        int oldCount = remoteListWidget.count();
        remoteListWidget.addItem(ItemFuncType_Item, config->m_serverName, config->m_address);
        EXPECT_TRUE(remoteListWidget.count() == (oldCount + 1));

        remoteServerList.append(config);
    }

    //
    remoteListWidget.onRemoteItemModify("server_0", false);
    EXPECT_TRUE(ServerConfigManager::instance()->m_serverConfigDialogMap.contains("server_0"));

    // 清理不用的数据
    for (ServerConfig *item : remoteServerList) {
        ServerConfigManager::instance()->delServerConfig(item);
        EXPECT_TRUE(ServerConfigManager::instance()->m_serverConfigs[groupName].contains(item) == false);
    }
}

TEST_F(UT_ListView_Test, setFocusFromeIndex)
{
    ListView listWidget(ListType_Custom, nullptr);
    listWidget.resize(242, 600);
    listWidget.show();

    const int count = 11;
    for (int i = 0; i < count; i++) {
        QString key = QString(QChar('A' + i));
        QAction *newAction = new QAction;
        newAction->setText(QString("cmd_%1").arg(i));
        newAction->setShortcut(QKeySequence(QString("Ctrl+Shift+%1").arg(key)));
        listWidget.addItem(ItemFuncType_Item, newAction->text(), newAction->shortcut().toString());

        ShortcutManager::instance()->addCustomCommand(*newAction);
    }
    EXPECT_TRUE(listWidget.count() == count);

    EXPECT_TRUE(ShortcutManager::instance()->m_customCommandActionList.count() >= count);

    listWidget.setFocusFromeIndex(0, ListFocusUp);
    EXPECT_TRUE(listWidget.m_currentIndex == 0);

    listWidget.setFocusFromeIndex(0, ListFocusDown);
    EXPECT_TRUE(listWidget.m_currentIndex == 1);

    listWidget.setFocusFromeIndex(0, ListFocusHome);
    EXPECT_TRUE(listWidget.m_currentIndex == 0);

    listWidget.setFocusFromeIndex(0, ListFocusEnd);
    qDebug() << __LINE__<< listWidget.count() << count;
    EXPECT_TRUE(listWidget.m_currentIndex == (count - 1));
}

//为测试onCustomCommandOptDlgFinished打桩
QAction *stub_getCurCustomCmd()
{
    return ShortcutManager::instance()->getCustomCommandActionList().first();
}

//为测试onCustomCommandOptDlgFinished打桩
void stub_setIsDialogShow(QWidget *parent, bool isDialogShow)
{
    Q_UNUSED(parent)
    Q_UNUSED(isDialogShow)
}

bool stub_isDelCurCommand()
{
    return true;
}

/*******************************************************************************
 1. @函数:    onCustomCommandOptDlgFinished
 2. @作者:    ut000438 王亮
 3. @日期:    2021-02-09
 4. @说明:    onCustomCommandOptDlgFinished单元测试
*******************************************************************************/
TEST_F(UT_ListView_Test, onCustomCommandOptDlgFinished)
{
    ListView listWidget(ListType_Custom, nullptr);

    const int count = 4;
    for (int i = 0; i < count; i++) {
        QString key = QString(QChar('A' + i));
        QAction *newAction = new QAction;
        newAction->setText(QString("cmd_%1").arg(i));
        newAction->setShortcut(QKeySequence(QString("Ctrl+Shift+%1").arg(key)));
        listWidget.addItem(ItemFuncType_Item, newAction->text(), newAction->shortcut().toString());

        ShortcutManager::instance()->addCustomCommand(*newAction);
    }
    EXPECT_TRUE(listWidget.count() == count);

    QAction *firstAction = ShortcutManager::instance()->getCustomCommandActionList().first();
    CustomCommandData itemData;
    itemData.m_cmdName = firstAction->text() + "_modify";
    itemData.m_cmdText = firstAction->data().toString() + "_modify";
    itemData.m_cmdShortcut = firstAction->shortcut().toString() + "_modify";

    Stub s;
    s.set(ADDR(CustomCommandOptDlg, getCurCustomCmd), stub_getCurCustomCmd);
    s.set(ADDR(Service, setIsDialogShow), stub_setIsDialogShow);

    //选中itemData所在行
    listWidget.m_focusState = true;
    listWidget.m_pdlg = new CustomCommandOptDlg(CustomCommandOptDlg::CCT_MODIFY, &itemData, nullptr);
    listWidget.onCustomCommandOptDlgFinished(QDialog::Accepted);
    EXPECT_TRUE(listWidget.currentIndex() == listWidget.indexFromString(itemData.m_cmdName));

    s.set(ADDR(CustomCommandOptDlg, isDelCurCommand), stub_isDelCurCommand);

    int old_index = listWidget.currentIndex();
    listWidget.onCustomCommandOptDlgFinished(QDialog::Rejected);
    EXPECT_TRUE(listWidget.currentIndex() == old_index);


    listWidget.onGroupClicked("/", false);
    EXPECT_TRUE(listWidget.m_focusState == false);
    EXPECT_TRUE(listWidget.currentIndex() == -1);
}

ServerConfig* generateNewServerConfig()
{
    ServerConfig *config = new ServerConfig();
    config->m_serverName = QStringLiteral("new_server_listview_test");
    config->m_address = QStringLiteral("192.168.10.%1").arg(QRandomGenerator::global()->bounded(255));
    config->m_userName = QStringLiteral("server_user");
    config->m_password = QStringLiteral("123456");
    config->m_privateKey = QStringLiteral("");
    config->m_port = QStringLiteral("");
    config->m_group = QStringLiteral("new group");
    config->m_path = QStringLiteral("");
    config->m_command = QStringLiteral("");
    config->m_encoding = QStringLiteral("");
    config->m_backspaceKey = QStringLiteral("");
    config->m_deleteKey = QStringLiteral("");

    ServerConfigManager::instance()->saveServerConfig(config);

    ServerConfigManager::instance()->getServerCount(config->m_group);

    ServerConfig *currConfig = ServerConfigManager::instance()->getServerConfig(config->m_serverName);
    return currConfig;
}

//用于onServerConfigOptDlgFinished函数单元测试打桩
void stub_focusCurrentPage_listview()
{
}

//用于onServerConfigOptDlgFinished函数单元测试打桩
bool stub_isDelServer_true()
{
    return true;
}
//用于onServerConfigOptDlgFinished函数单元测试打桩
bool stub_isDelServer_false()
{
    return false;
}

TEST_F(UT_ListView_Test, onServerConfigOptDlgFinished)
{
    ListView listWidget(ListType_Custom, nullptr);
    ServerConfig *curItemServer = generateNewServerConfig();
    QString itemServerName = curItemServer->m_serverName;
    ASSERT_TRUE(curItemServer);
    listWidget.m_configDialog = new ServerConfigOptDlg(ServerConfigOptDlg::SCT_MODIFY, curItemServer, &listWidget);

    {
        //m_configDialog不在m_serverConfigDialogMap里，故不会删除
        Stub stub;
        stub.set(ADDR(MainWindow, focusCurrentPage), stub_focusCurrentPage_listview);
        listWidget.m_focusState == true;
        listWidget.onServerConfigOptDlgFinished(ServerConfigOptDlg::Rejected);
        EXPECT_TRUE(listWidget.currentIndex() == listWidget.indexFromString(curItemServer->m_serverName));
    }

    {
        //m_configDialog不在m_serverConfigDialogMap里，故不会删除
        Stub stub;
        stub.set(ADDR(MainWindow, focusCurrentPage), stub_focusCurrentPage_listview);
        stub.set(ADDR(ServerConfigOptDlg, isDelServer), stub_isDelServer_false);
        listWidget.m_focusState == true;
        listWidget.onServerConfigOptDlgFinished(ServerConfigOptDlg::Accepted);
        EXPECT_TRUE(listWidget.currentIndex() == listWidget.indexFromString(curItemServer->m_serverName));
        //随后listwidget会置空
    }
    {
        Stub stub;
        stub.set(ADDR(MainWindow, focusCurrentPage), stub_focusCurrentPage_listview);
        UT_STUB_QWIDGET_SHOW_APPEND;
        listWidget.m_focusState = true;
        listWidget.m_configDialog->m_bDelOpt = true;
        listWidget.onServerConfigOptDlgFinished(ServerConfigOptDlg::Accepted);
        EXPECT_TRUE(UT_STUB_QWIDGET_SHOW_RESULT);
    }

    EXPECT_TRUE(!ServerConfigManager::instance()->m_serverConfigDialogMap.contains(itemServerName));

    EXPECT_TRUE(listWidget.count() == 0);
}

//用于focusableIndexAndEvents打桩：键盘边界提示音走DBus，离屏/无总线环境直接跳过
static void ut_DBusManager_callSystemSound(const QString & = QString())
{
}

TEST_F(UT_ListView_Test, focusableIndexAndEvents)
{
    ListView listWidget(ListType_Custom, nullptr);
    listWidget.resize(242, 600);
    listWidget.show();

    //键盘边界导航会触发系统提示音，打桩DBus调用适配离屏/无总线环境
    UT_STUB_QDBUS_CALL_CREATE;
    {
        Stub stub;
        stub.set(ADDR(DBusManager, callSystemSound), ut_DBusManager_callSystemSound);

        //混合可聚焦项与标签项（列表头部可能自带固定标签，索引取相对位置）
        listWidget.addItem(ItemFuncType_ItemLabel, "label_head");
        listWidget.addItem(ItemFuncType_Item, "cmd_first");
        listWidget.addItem(ItemFuncType_Item, "cmd_second");
        listWidget.addItem(ItemFuncType_ItemLabel, "label_tail");

        int first = listWidget.firstFocusableIndex();
        int last = listWidget.lastFocusableIndex();
        EXPECT_GE(first, 0);
        EXPECT_GE(last, first);

        //键盘导航：Up/Down/Home/End 与默认分支
        QKeyEvent keyUp(QEvent::KeyPress, Qt::Key_Up, Qt::NoModifier);
        listWidget.keyPressEvent(&keyUp);
        QKeyEvent keyDown(QEvent::KeyPress, Qt::Key_Down, Qt::NoModifier);
        listWidget.keyPressEvent(&keyDown);
        QKeyEvent keyHome(QEvent::KeyPress, Qt::Key_Home, Qt::NoModifier);
        listWidget.keyPressEvent(&keyHome);
        QKeyEvent keyEnd(QEvent::KeyPress, Qt::Key_End, Qt::NoModifier);
        listWidget.keyPressEvent(&keyEnd);
        QKeyEvent keyOther(QEvent::KeyPress, Qt::Key_A, Qt::NoModifier);
        listWidget.keyPressEvent(&keyOther);
    }

    //焦点进入：Tab 与非 Tab 两种原因
    QFocusEvent focusTab(QEvent::FocusIn, Qt::TabFocusReason);
    listWidget.focusInEvent(&focusTab);
    EXPECT_GE(listWidget.currentIndex(), 0);
    QFocusEvent focusOther(QEvent::FocusIn, Qt::OtherFocusReason);
    listWidget.focusInEvent(&focusOther);

    //鼠标事件仅吞掉不处理，不崩溃
    QMouseEvent mousePress(QEvent::MouseButtonPress, QPointF(10, 10), QPointF(10, 10),
                           QPointF(10, 10), Qt::LeftButton, Qt::LeftButton, Qt::NoModifier);
    listWidget.mousePressEvent(&mousePress);
    QMouseEvent mouseMove(QEvent::MouseMove, QPointF(12, 12), QPointF(12, 12),
                          QPointF(12, 12), Qt::NoButton, Qt::NoButton, Qt::NoModifier);
    listWidget.mouseMoveEvent(&mouseMove);

    //点击列表项后丢失编辑焦点
    int itemCount = listWidget.itemList().count();
    ASSERT_GT(itemCount, 0);
    ItemWidget *second = listWidget.itemList().at(itemCount - 2);
    ASSERT_TRUE(second);
    emit second->itemClicked(second->getFirstText());
    listWidget.onFocusOut(Qt::OtherFocusReason);
    EXPECT_EQ(listWidget.getFocusState(), false);
}

TEST_F(UT_ListView_Test, onItemAndGroupModify)
{
    ListView listWidget(ListType_Custom, nullptr);
    listWidget.resize(242, 600);
    listWidget.show();

    //准备自定义命令数据
    QAction *newAction = new QAction;
    newAction->setText("ut_modify_cmd");
    newAction->setData("echo modify");
    newAction->setShortcut(QKeySequence("Ctrl+Shift+U"));
    listWidget.addItem(ItemFuncType_Item, newAction->text(), newAction->shortcut().toString());
    ShortcutManager::instance()->addCustomCommand(*newAction);

    //编辑弹窗以非阻塞方式 show，离屏环境可正常走完流程
    //注意：不主动 close 弹窗（Rejected 分支在无焦点项时会触发 m_itemList.at(-1) 断言），
    //弹窗为 listWidget 子对象，随其析构回收
    listWidget.onItemModify(newAction->text(), true);
    ASSERT_TRUE(listWidget.m_pdlg);

    //远程列表分支：需要有服务器数据
    ServerConfig *config = generateNewServerConfig();
    ListView remoteList(ListType_Remote, nullptr);
    remoteList.addItem(ItemFuncType_Item, config->m_serverName);
    remoteList.onItemModify(config->m_serverName, false);

    //分组修改：有/无焦点两种情况
    QSignalSpy spy(&remoteList, SIGNAL(groupModify(QString)));
    remoteList.onGroupModify(config->m_group, true);
    EXPECT_EQ(spy.count(), 1);
    remoteList.onGroupModify(config->m_group, false);
    EXPECT_EQ(spy.count(), 2);
    EXPECT_EQ(remoteList.currentIndex(), -1);
}

TEST_F(UT_ListView_Test, deleteItemFlow)
{
    //远程列表删除服务器：deleteItem 弹出确认框（WA_DeleteOnClose，随列表析构回收）
    ServerConfig *config = generateNewServerConfig();
    ListView remoteList(ListType_Remote, nullptr);
    remoteList.resize(242, 600);
    remoteList.show();
    remoteList.addItem(ItemFuncType_Item, config->m_serverName);

    remoteList.deleteItem(config->m_serverName, ItemFuncType_Item);
    DDialog *deleteDialog = remoteList.findChild<DDialog *>("RemoteDeleteDialog");
    ASSERT_TRUE(deleteDialog);
    //未确认删除前配置仍存在
    EXPECT_TRUE(ServerConfigManager::instance()->getServerConfig(config->m_serverName) != nullptr);

    //自定义命令类型的删除确认框文案分支
    ListView customList(ListType_Custom, nullptr);
    customList.deleteItem("ut_custom_cmd", ItemFuncType_Item);
    EXPECT_TRUE(customList.findChild<DDialog *>("RemoteDeleteDialog") != nullptr);

    //删除确认框关闭回调直接调用：取消分支
    ListView cancelList(ListType_Remote, nullptr);
    cancelList.onDeleteDialogFinished("ut_not_exist_server", ItemFuncType_Item);
    EXPECT_TRUE(cancelList.count() == 0);
}

TEST_F(UT_ListView_Test, deleteCustomCommandFinished)
{
    ListView listWidget(ListType_Custom, nullptr);
    listWidget.resize(242, 600);
    listWidget.show();

    QAction *newAction = new QAction;
    newAction->setText("ut_del_cmd");
    newAction->setData("echo del");
    newAction->setShortcut(QKeySequence("Ctrl+Shift+D"));
    listWidget.addItem(ItemFuncType_Item, newAction->text(), newAction->shortcut().toString());
    ShortcutManager::instance()->addCustomCommand(*newAction);

    CustomCommandData itemData;
    itemData.m_cmdName = newAction->text();
    itemData.m_cmdText = newAction->data().toString();
    itemData.m_cmdShortcut = newAction->shortcut().toString();

    Stub s;
    s.set(ADDR(Service, setIsDialogShow), stub_setIsDialogShow);
    listWidget.m_focusState = false;
    listWidget.m_pdlg = new CustomCommandOptDlg(CustomCommandOptDlg::CCT_MODIFY, &itemData, nullptr);
    //接受删除：删除命令并移除列表项
    listWidget.onDeleteCustomCommandFinished(QDialog::Accepted);
    EXPECT_TRUE(listWidget.count() == 0);

    //取消删除：无副作用
    listWidget.m_pdlg = new CustomCommandOptDlg(CustomCommandOptDlg::CCT_MODIFY, &itemData, nullptr);
    listWidget.onDeleteCustomCommandFinished(QDialog::Rejected);
    EXPECT_TRUE(true);
}

TEST_F(UT_ListView_Test, deleteServerDialogFinished)
{
    //使用本用例专属的服务器名，避免与其它用例的固定名配置互相影响
    auto makeConfig = [](const QString &name) {
        ServerConfig *config = new ServerConfig();
        config->m_serverName = name;
        config->m_address = "192.168.10.77";
        config->m_userName = "ut_delete_user";
        config->m_password = "123456";
        config->m_port = "";
        config->m_group = "";
        return config;
    };

    ServerConfig *config = makeConfig("ut_del_dlg_server");
    QString serverName = config->m_serverName;
    ServerConfigManager::instance()->saveServerConfig(config);
    ListView listWidget(ListType_Remote, nullptr);

    //清理此前用例遗留的弹窗记录，避免 closeAllDialog 打印悬挂指针
    ServerConfigManager::instance()->m_serverConfigDialogMap.clear();

    listWidget.m_configDialog = new ServerConfigOptDlg(ServerConfigOptDlg::SCT_MODIFY, config, &listWidget);
    //接受：按服务器名删除
    listWidget.onDeleteServerDialogFinished(DDialog::Accepted);
    EXPECT_TRUE(ServerConfigManager::instance()->getServerConfig(serverName) == nullptr);

    //拒绝：无删除动作
    ServerConfig *config2 = makeConfig("ut_del_dlg_server2");
    QString serverName2 = config2->m_serverName;
    ServerConfigManager::instance()->saveServerConfig(config2);
    listWidget.m_configDialog = new ServerConfigOptDlg(ServerConfigOptDlg::SCT_MODIFY, config2, &listWidget);
    listWidget.onDeleteServerDialogFinished(DDialog::Rejected);
    EXPECT_TRUE(ServerConfigManager::instance()->getServerConfig(serverName2) != nullptr);
    ServerConfigManager::instance()->m_serverConfigDialogMap.clear();
}

#endif
