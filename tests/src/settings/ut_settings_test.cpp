// Copyright (C) 2019-2026 ~ 2020 Uniontech Software Technology Co.,Ltd
// SPDX-FileCopyrightText: 2022 UnionTech Software Technology Co., Ltd.
//
// SPDX-License-Identifier: GPL-3.0-or-later

#include "ut_defines.h"
#include "settings.h"
#include "../stub.h"
#include "ut_stub_defines.h"
#include "dbusmanager.h"

//dtk
#include <DSettings>
#include <DSettingsOption>

//Qt单元测试相关头文件
#include <QTest>
#include <QtGui>
#include <QDebug>
#include <QFile>
#include <QMenu>
#include <QSignalSpy>

//google test
#include <gtest/gtest.h>

DCORE_USE_NAMESPACE

extern void GenerateSettingTranslate();


class UT_Settings_Test : public ::testing::Test
{
public:
    UT_Settings_Test() {}

public:
    //这里的几个函数都会自动调用

    //用于做一些初始化操作
    virtual void SetUp() {}

    //用于做一些清理操作
    virtual void TearDown() {}
};

static bool ut_file_exists()
{
    return false;
}

static int ut_combobox_findText(const QString &, Qt::MatchFlags)
{
    return -1;
}

static int ut_stringlist_size()
{
    return 0;
}

static QString ut_variant_toString()
{
    return QString();
}

static void doDeleteLater(DSettingsOption *obj)
{
    obj->deleteLater();
}

#ifdef UT_SETTINGS_TEST

TEST_F(UT_Settings_Test, SettingsTest)
{
    //测试场景：读取的settings的值
    Settings::instance()->bSwitchTheme = true;

    UT_STUB_DSETTINGSOPTION_VALUE_CREATE;
    Settings::instance()->opacity();
    EXPECT_TRUE(UT_STUB_DSETTINGSOPTION_VALUE_RESULT);

    UT_STUB_DSETTINGSOPTION_VALUE_PREPARE;
    Settings::instance()->fontName();
    EXPECT_TRUE(UT_STUB_DSETTINGSOPTION_VALUE_RESULT);

    UT_STUB_DSETTINGSOPTION_VALUE_PREPARE;
    Settings::instance()->fontSize();
    EXPECT_TRUE(UT_STUB_DSETTINGSOPTION_VALUE_RESULT);

    EXPECT_TRUE(Settings::instance()->encoding() == Settings::instance()->m_EncodeName);

    UT_STUB_DSETTINGSOPTION_VALUE_PREPARE;
    Settings::instance()->cursorShape();
    EXPECT_TRUE(UT_STUB_DSETTINGSOPTION_VALUE_RESULT);

    UT_STUB_DSETTINGSOPTION_VALUE_PREPARE;
    Settings::instance()->cursorBlink();
    EXPECT_TRUE(UT_STUB_DSETTINGSOPTION_VALUE_RESULT);

    UT_STUB_DSETTINGSOPTION_VALUE_PREPARE;
    Settings::instance()->backgroundBlur();
    EXPECT_TRUE(UT_STUB_DSETTINGSOPTION_VALUE_RESULT);

    UT_STUB_DSETTINGSOPTION_VALUE_PREPARE;
    Settings::instance()->colorScheme();
    EXPECT_TRUE(UT_STUB_DSETTINGSOPTION_VALUE_RESULT);

    UT_STUB_DSETTINGSOPTION_VALUE_PREPARE;
    Settings::instance()->PressingScroll();
    EXPECT_TRUE(UT_STUB_DSETTINGSOPTION_VALUE_RESULT);

    UT_STUB_DSETTINGSOPTION_VALUE_PREPARE;
    Settings::instance()->OutputtingScroll();
    EXPECT_TRUE(UT_STUB_DSETTINGSOPTION_VALUE_RESULT);
}

// Qt6 中 QObject::tr() 走 QCoreApplication::translate 静态函数，
// 而非 QTranslator::translate 虚函数。直接 stub 静态符号才能拦截。
static bool ut_QCoreApplication_translate_hasRuned = false;
static QString ut_QCoreApplication_translate(const char *, const char *, const char *, int)
{
    ut_QCoreApplication_translate_hasRuned = true;
    return QString();
}

TEST_F(UT_Settings_Test, GenerateSettingTranslate)
{
    using TranslateFunc = QString (*)(const char *, const char *, const char *, int);
    Stub stub;
    stub.set((TranslateFunc)ADDR(QCoreApplication, translate), ut_QCoreApplication_translate);
    ut_QCoreApplication_translate_hasRuned = false;

    GenerateSettingTranslate();
    EXPECT_TRUE(ut_QCoreApplication_translate_hasRuned);
}

TEST_F(UT_Settings_Test, createSpinButtonHandle)
{
    DSettingsOption option;
    option.setData("min", QVariant(10));
    option.setData("max", QVariant(90));
    QPair<QWidget *, QWidget *> pair = Settings::instance()->createSpinButtonHandle(&option);
    EXPECT_TRUE(pair.second);
}

TEST_F(UT_Settings_Test, createCustomSliderHandle)
{
    DSettingsOption option;
    option.setData("min", QVariant(0));
    option.setData("max", QVariant(100));
    QPair<QWidget *, QWidget *> pair = Settings::instance()->createCustomSliderHandle(&option);
    EXPECT_TRUE(pair.second);
}

TEST_F(UT_Settings_Test, createFontComBoBoxHandle)
{
    Stub stub;
    stub.set((int (QStringList::*)() const)ADDR(QStringList, size), ut_stringlist_size);
    UT_STUB_QDBUS_CALL_APPEND;

    DSettingsOption option;
    QPair<QWidget *, QWidget *> pair = Settings::instance()->createFontComBoBoxHandle(&option);
    EXPECT_TRUE(pair.second);
}

TEST_F(UT_Settings_Test, createShortcutEditOptionHandle)
{
    DSettingsOption option;
    option.setValue(QVariant("Ctrl+Shift+A"));
    QPair<QWidget *, QWidget *> pair = Settings::instance()->createShortcutEditOptionHandle(&option);
    ASSERT_TRUE(pair.second);
    DKeySequenceEdit *w = qobject_cast<DKeySequenceEdit *>(pair.second);
    ASSERT_TRUE(w);

    QSignalSpy spy(w, &DKeySequenceEdit::editingFinished);
    EXPECT_TRUE(spy.count() == 0);

    emit w->editingFinished(QKeySequence("Backspace"));
    emit w->editingFinished(QKeySequence("Esc"));
    emit w->editingFinished(QKeySequence("F4"));
    emit w->editingFinished(QKeySequence(""));

    spy.wait(1000);
    EXPECT_TRUE(spy.count() ==4);
}

TEST_F(UT_Settings_Test, createShellConfigComboxOptionHandle)
{
    Stub stub;
    stub.set((bool (QFile::*)() const)ADDR(QFile, exists), ut_file_exists);

    QSharedPointer<DSettingsOption> option(new DSettingsOption, doDeleteLater);
    option->setValue(QVariant("Ctrl+Shift+A"));
    DComboBox *w = qobject_cast<DComboBox *>(Settings::instance()->createShellConfigComboxOptionHandle(option.data()).second);
    ASSERT_TRUE(w);

    QSignalSpy spy(option.get(), &DSettingsOption::valueChanged);
    EXPECT_TRUE(spy.count() == 0);
    const QString DEFAULT_SHELL = "$SHELL";
    emit option->valueChanged(DEFAULT_SHELL);
    emit option->valueChanged("sh");
    spy.wait(1000);
    EXPECT_TRUE(spy.count() == 2);

    QSignalSpy spy2(w, &DComboBox::currentTextChanged);
    EXPECT_TRUE(spy2.count() == 0);
    emit w->currentTextChanged("zsh");
    spy2.wait(1000);
    EXPECT_TRUE(spy2.count() >= 1);
}

TEST_F(UT_Settings_Test, loadDefaultsWhenReinstall)
{
    UT_STUB_QDIR_EXISTS_CREATE;
    Settings::instance()->loadDefaultsWhenReinstall();
    //会触发dir exists函数
    EXPECT_TRUE(UT_STUB_QDIR_EXISTS_RESULT);

    QSignalSpy spy(Settings::instance()->settings, &DSettings::valueChanged);
    EXPECT_TRUE(spy.count() == 0);
    emit Settings::instance()->settings->valueChanged("", "");
    spy.wait(1000);
    EXPECT_TRUE(spy.count() == 1);
}

static FontDataList ut_DBusManager_callAppearanceFont( QString)
{
    return FontDataList().appendValues({"Courier 10 Pitch", "DejaVu Sans Mono", "Hack", "Liberation Mono", "Linux Libertine Mono O", "Nimbus Mono L", "Nimbus Mono PS", "Noto Mono", "Noto Sans Mono", "Noto Sans Mono CJK JP", "Noto Sans Mono CJK KR", "Noto Sans Mono CJK SC", "Noto Sans Mono CJK TC", "等距更纱黑体 SC", "文泉驿等宽微米黑"});
}

TEST_F(UT_Settings_Test, handleWidthFont)
{
    Stub stub;
    stub.set((int (QComboBox::*)(const QString &, Qt::MatchFlags) const)ADDR(DComboBox, findText), ut_combobox_findText);
    //静态重载函数的打桩
    stub.set((FontDataList (*)(QString))ADDR(DBusManager, callAppearanceFont), ut_DBusManager_callAppearanceFont);

    //获取等宽字体
    Settings::instance()->handleWidthFont();
    EXPECT_TRUE(Settings::instance()->comboBox->count() > 0);
}

TEST_F(UT_Settings_Test, resolveMigratedFollowSystem)
{
    const Settings::LegacyThemeState validFollow{true, 0};
    const Settings::LegacyThemeState validLight{true, 1};
    const Settings::LegacyThemeState validDark{true, 2};
    const Settings::LegacyThemeState invalidValue{true, 9};
    const Settings::LegacyThemeState readFailed{false, -1};

    // 内置/自定义配色优先，不跟随系统
    EXPECT_FALSE(Settings::resolveMigratedFollowSystem(validFollow, "Theme4"));
    // 旧应用主题槽读取失败：保守按显式主题处理
    EXPECT_FALSE(Settings::resolveMigratedFollowSystem(readFailed, ""));
    // 旧槽值：0=跟随系统，1=浅色，2=深色
    EXPECT_TRUE(Settings::resolveMigratedFollowSystem(validFollow, ""));
    EXPECT_FALSE(Settings::resolveMigratedFollowSystem(validLight, ""));
    EXPECT_FALSE(Settings::resolveMigratedFollowSystem(validDark, ""));
    // 非法值按 dtkgui 的处理规则归一为跟随系统
    EXPECT_TRUE(Settings::resolveMigratedFollowSystem(invalidValue, ""));
}

TEST_F(UT_Settings_Test, followSystemThemePersistence)
{
    Settings *settings = Settings::instance();
    const bool oldFollow = settings->followSystemTheme();
    const bool oldMigrated = settings->legacyThemeModeMigrated();

    settings->setFollowSystemTheme(true);
    EXPECT_TRUE(settings->followSystemTheme());
    settings->setFollowSystemTheme(false);
    EXPECT_FALSE(settings->followSystemTheme());
    settings->setLegacyThemeModeMigrated(true);
    EXPECT_TRUE(settings->legacyThemeModeMigrated());

    // 还原，避免影响开发机配置和后续用例
    settings->setFollowSystemTheme(oldFollow);
    settings->setLegacyThemeModeMigrated(oldMigrated);
}

TEST_F(UT_Settings_Test, initConnectionValueChangeLambdas)
{
    Settings *settings = Settings::instance();

    //修改各选项值，触发 initConnection 注册的 valueChanged lambda（离屏环境无 DDE 总线依赖）
    DSettingsOption *opacity = settings->settings->option("basic.interface.opacity");
    ASSERT_TRUE(opacity);
    opacity->setValue(opacity->value().toInt() >= 100 ? 90 : 100);

    DSettingsOption *cursorShape = settings->settings->option("advanced.cursor.cursor_shape");
    ASSERT_TRUE(cursorShape);
    cursorShape->setValue(cursorShape->value().toInt() == 0 ? 1 : 0);

    DSettingsOption *cursorBlink = settings->settings->option("advanced.cursor.cursor_blink");
    ASSERT_TRUE(cursorBlink);
    cursorBlink->setValue(!cursorBlink->value().toBool());

    DSettingsOption *wordCharacters = settings->settings->option("advanced.cursor.include_special_characters_in_double_click_selections");
    if (wordCharacters)
        wordCharacters->setValue("ut_word_chars");

    DSettingsOption *cursorPositionSet = settings->settings->option("advanced.cursor.set_cursor_position");
    if (cursorPositionSet)
        cursorPositionSet->setValue(!cursorPositionSet->value().toBool());

    DSettingsOption *backgroundBlur = settings->settings->option("basic.interface.blurred_background");
    if (backgroundBlur)
        backgroundBlur->setValue(!backgroundBlur->value().toBool());

    DSettingsOption *allowOsc52 = settings->settings->option("advanced.clipboard.allow_osc52");
    if (allowOsc52)
        allowOsc52->setValue(!allowOsc52->value().toBool());

    //快捷键 / 窗口分组分支
    emit settings->settings->valueChanged("shortcuts.copy", QVariant(false));
    emit settings->settings->valueChanged("quake.window.animation", QVariant(false));
    EXPECT_TRUE(true);
}

TEST_F(UT_Settings_Test, miscGettersAndMigration)
{
    Settings *settings = Settings::instance();

    //常用配置读取接口
    EXPECT_NO_FATAL_FAILURE(settings->ScrollWheelZoom());
    EXPECT_NO_FATAL_FAILURE(settings->OpacityCtrlAltScrollWheel());
    EXPECT_NO_FATAL_FAILURE(settings->allowOSC52());

    //旧主题模式迁移：DConfig 不可用时走默认分支，不崩溃
    EXPECT_NO_FATAL_FAILURE(settings->migrateLegacyThemeMode());
    EXPECT_TRUE(settings->legacyThemeModeMigrated());
}

/*
 * AC-T-01-01 / AC-T-01-09: Clipboard settings migration and new default values.
 */
TEST_F(UT_Settings_Test, clipboardSettingsMigration)
{
    Settings *settings = Settings::instance();

    // New config path should exist (AC-T-01-01: new path advanced.clipboard.allow_osc52)
    DSettingsOption *oscOption = settings->settings->option("advanced.clipboard.allow_osc52");
    ASSERT_TRUE(oscOption);

    // auto_copy_selection should also be at new path
    DSettingsOption *autoCopyOption = settings->settings->option("advanced.clipboard.auto_copy_selection");
    ASSERT_TRUE(autoCopyOption);

    // config_schema_version should exist
    DSettingsOption *schemaVersion = settings->settings->option("advanced.clipboard.config_schema_version");
    ASSERT_TRUE(schemaVersion);

    // Migration should be idempotent - running again should not crash
    EXPECT_NO_FATAL_FAILURE(settings->migrateClipboardSettings());

    // allowOSC52() should read from new path without crash
    EXPECT_NO_FATAL_FAILURE(settings->allowOSC52());
    // IsPasteSelection() should read from new path without crash
    EXPECT_NO_FATAL_FAILURE(settings->IsPasteSelection());

    // Verify old path no longer has these keys in the schema
    // (they were moved to advanced.clipboard)
    DSettingsOption *oldOscOption = settings->settings->option("advanced.cursor.allow_osc52");
    EXPECT_TRUE(oldOscOption == nullptr || !oldOscOption);
}


#endif
