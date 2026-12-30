// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <QList>
#include <QPointer>
#include <functional>

class QAction;
class QLabel;
class QMainWindow;
class QPushButton;
class QHBoxLayout;
class QSortFilterProxyModel;
class QStackedWidget;
class QToolBar;
class QWidget;
class MinecraftInstance;
class HuesosHome;

struct HuesosActions {
    QAction *launch, *addInstance, *folder, *settings, *accounts, *about;
    std::function<void(const QString&)> select;
};

class HuesosShell {
   public:
    HuesosShell(QMainWindow* window, QHBoxLayout* central, QWidget* view, QList<QToolBar*> replaced, QToolBar* details,
                QSortFilterProxyModel* filter, HuesosActions actions);
    void setInstance(MinecraftInstance* instance);
    void hideReplacedBars();

   private:
    void refreshRecent();
    void openPage(const QString& page);
    void showPage(int index);
    void refreshStatus();
    void applyVisualTheme();

    QList<QToolBar*> m_replaced;
    HuesosActions m_actions;
    QPointer<MinecraftInstance> m_instance;
    QToolBar* m_details;
    QToolBar* m_side = nullptr;
    QString m_lastTheme;
    HuesosHome* m_home;
    QStackedWidget* m_stack;
    QAction* m_homeAction = nullptr;
    QAction* m_libraryAction = nullptr;
    quint64 m_cpuIdle = 0, m_cpuTotal = 0;
    QList<QAction*> m_instanceOnly;
};
