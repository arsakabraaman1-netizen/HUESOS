// SPDX-License-Identifier: GPL-3.0-only
#include "HuesosShell.h"

#include <QAction>
#include <QActionGroup>
#include <QCoreApplication>
#include <QDateTime>
#include <QFile>
#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QLineEdit>
#include <QMainWindow>
#include <QMenu>
#include <QPainter>
#include <QPainterPath>
#include <QProgressBar>
#include <QPushButton>
#include <QSortFilterProxyModel>
#include <QStackedWidget>
#include <QStatusBar>
#include <QTimer>
#include <QToolBar>
#include <QToolButton>
#include <QVBoxLayout>
#include <QFont>
#include <algorithm>

#ifdef Q_OS_WIN
#include <windows.h>
#endif

#include "Application.h"
#include "BuildConfig.h"
#include "InstanceList.h"
#include "icons/IconList.h"
#include "minecraft/MinecraftInstance.h"
#include "minecraft/auth/AccountList.h"

namespace {
QString ru(const char* s) { return QString::fromUtf8(s); }

QString versionLine(MinecraftInstance* instance)
{
    QFile file(instance->instanceRoot() + "/mmc-pack.json");
    if (!file.open(QIODevice::ReadOnly)) return "Minecraft";
    const QMap<QString, QString> names = {
        { "net.minecraft", "Minecraft" }, { "net.minecraftforge", "Forge" },
        { "net.neoforged", "NeoForge" }, { "net.fabricmc.fabric-loader", "Fabric" },
        { "org.quiltmc.quilt-loader", "Quilt" }
    };
    QStringList parts;
    const auto components = QJsonDocument::fromJson(file.readAll()).object().value("components").toArray();
    for (const auto& value : components) {
        const auto c = value.toObject();
        const auto name = names.value(c.value("uid").toString());
        if (!name.isEmpty()) parts << name + " " + c.value("version").toString();
    }
    return parts.isEmpty() ? QString("Minecraft") : parts.join(ru("  •  "));
}

QFrame* card(QWidget* parent, const QString& title, QVBoxLayout*& body)
{
    auto* frame = new QFrame(parent);
    frame->setObjectName("panel");
    body = new QVBoxLayout(frame);
    body->setContentsMargins(16, 12, 16, 14);
    body->setSpacing(9);
    auto* label = new QLabel(title, frame);
    label->setObjectName("sectionTitle");
    body->addWidget(label);
    return frame;
}

QPushButton* button(const QString& text, QWidget* parent)
{
    auto* b = new QPushButton(text, parent);
    b->setCursor(Qt::PointingHandCursor);
    return b;
}

QIcon glyph(const QString& kind)
{
    QPixmap pix(64, 64);
    pix.fill(Qt::transparent);
    QPainter p(&pix);
    p.setRenderHint(QPainter::Antialiasing);
    p.scale(2.0, 2.0);
    p.setPen(QPen(QColor("#F4F5F2"), 2.1, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    if (kind == "home") {
        p.drawPolyline(QPolygonF({{3,11},{12,3},{21,11}}));
        p.drawPolyline(QPolygonF({{6,10},{6,21},{18,21},{18,10}}));
        p.fillRect(QRectF(10,14,4,7), QColor("#F4F5F2"));
    } else if (kind == "cube") {
        p.drawPolygon(QPolygonF({{12,2},{21,7},{21,17},{12,22},{3,17},{3,7}}));
        p.drawPolyline(QPolygonF({{3,7},{12,12},{21,7}})); p.drawLine(12,12,12,22);
    } else if (kind == "mod") {
        p.drawRoundedRect(QRectF(5,7,14,14),3,3);
        p.drawEllipse(QPointF(12,4),3,3); p.drawEllipse(QPointF(21,13),3,3);
    } else if (kind == "image") {
        p.drawRoundedRect(QRectF(3,4,18,16),2,2); p.drawEllipse(QPointF(8,9),1.5,1.5);
        p.drawPolyline(QPolygonF({{4,18},{10,13},{14,16},{17,12},{21,16}}));
    } else if (kind == "gear") {
        p.drawEllipse(QPointF(12,12),4,4); p.drawEllipse(QPointF(12,12),8,8);
        for(int i=0;i<8;++i){ p.save(); p.translate(12,12); p.rotate(i*45); p.drawLine(0,-9,0,-11); p.restore(); }
    } else if (kind == "user") {
        p.drawEllipse(QPointF(12,8),4,4); p.drawArc(QRectF(4,14,16,14),0,180*16);
    } else if (kind == "news") {
        p.drawRect(QRectF(4,5,14,15)); p.drawLine(7,9,15,9); p.drawLine(7,13,15,13);
        p.drawLine(7,17,12,17); p.drawPolyline(QPolygonF({{18,8},{22,5},{22,18},{18,15}}));
    } else {
        p.drawEllipse(QPointF(12,12),9,9); p.drawLine(12,11,12,17); p.drawPoint(12,7);
    }
    p.end();
    return QIcon(pix);
}

QPixmap cubeLogo()
{
    QPixmap pix(128, 112);
    pix.fill(Qt::transparent);
    QPainter p(&pix);
    p.setRenderHint(QPainter::Antialiasing);
    QPolygonF top{{64,8},{112,34},{64,60},{16,34}};
    QPolygonF left{{16,34},{64,60},{64,108},{16,82}};
    QPolygonF right{{64,60},{112,34},{112,82},{64,108}};
    p.setPen(QPen(QColor("#17251A"), 3));
    p.setBrush(QColor("#8BC34A")); p.drawPolygon(top);
    p.setBrush(QColor("#6A9F35")); p.drawPolygon(left);
    p.setBrush(QColor("#4D7D2A")); p.drawPolygon(right);
    p.setPen(Qt::NoPen);
    p.setBrush(QColor("#B5E36A"));
    p.drawPolygon(QPolygonF{{64,8},{91,23},{64,38},{37,23}});
    p.end();
    return pix;
}
} // namespace

class HuesosHome : public QWidget {
public:
    QPushButton *play=nullptr, *version=nullptr, *account=nullptr;
    QLabel *state=nullptr, *cpuText=nullptr, *ramText=nullptr;
    QProgressBar *cpu=nullptr, *ram=nullptr;
    QHBoxLayout* builds=nullptr;
    QPixmap background;

    explicit HuesosHome(QWidget* parent)
        : QWidget(parent), background(QCoreApplication::applicationDirPath() + "/background.png")
    {
        setObjectName("huesosHome");
        setAttribute(Qt::WA_StyledBackground, true);
        setStyleSheet(R"(
            QWidget#huesosHome { color:#F6F5EF; font-family:"Segoe UI"; }
            QLabel { background:transparent; color:#F6F5EF; }
            QFrame#panel { background:rgba(12,17,22,218); border:1px solid rgba(220,235,225,55); border-radius:17px; }
            QLabel#sectionTitle { font-size:17px; font-weight:800; color:#F7F7F1; }
            QLineEdit { color:#F4F4F0; background:rgba(12,18,26,205); border:1px solid rgba(255,255,255,45); border-radius:18px; padding:10px 15px; selection-background-color:#6FAD49; }
            QPushButton { color:#F4F5EF; background:rgba(31,40,46,225); border:1px solid rgba(225,238,226,55); border-radius:11px; padding:9px 13px; }
            QPushButton:hover { background:rgba(66,94,60,235); border-color:#A6D36B; }
            QPushButton:disabled { color:#8B9189; background:rgba(25,30,34,190); border-color:#424A47; }
            QToolButton { color:#F4F5EF; background:rgba(30,39,43,225); border:1px solid rgba(225,238,226,55); border-radius:11px; padding:8px; }
            QToolButton:hover { background:rgba(69,99,57,235); border-color:#A6D36B; }
            QPushButton#play { color:white; background:rgba(14,28,35,238); border:2px solid #E4C77A; border-radius:16px; font-size:25px; font-weight:900; padding:10px 30px; }
            QPushButton#play:hover { background:rgba(54,83,53,245); border-color:#F7DE9C; }
            QProgressBar { max-height:8px; border:0; border-radius:4px; background:rgba(220,230,220,45); }
            QProgressBar::chunk { border-radius:4px; background:#67C879; }
        )");
    }

protected:
    void paintEvent(QPaintEvent*) override
    {
        QPainter p(this);
        p.setRenderHint(QPainter::SmoothPixmapTransform);
        if (!background.isNull()) {
            const QSize scaled = background.size().scaled(size(), Qt::KeepAspectRatioByExpanding);
            p.drawPixmap(QRect(QPoint((width()-scaled.width())/2,(height()-scaled.height())/2),scaled), background);
            QLinearGradient shade(0,0,0,height());
            shade.setColorAt(0,QColor(5,10,17,75));
            shade.setColorAt(0.5,QColor(5,10,14,30));
            shade.setColorAt(1,QColor(5,10,12,125));
            p.fillRect(rect(),shade);
            if (property("miraculousTheme").toBool()) {
                p.fillRect(rect(), QColor(92, 8, 24, 72));
                p.setPen(Qt::NoPen);
                p.setBrush(QColor(15, 5, 10, 38));
                const int step = 92;
                for (int y = 30; y < height(); y += step)
                    for (int x = 28; x < width(); x += step)
                        p.drawEllipse(QPoint(x, y), 13, 13);
            }
        } else {
            p.fillRect(rect(), QColor("#263B2C"));
        }
    }
};

HuesosShell::HuesosShell(QMainWindow* window, QHBoxLayout* central, QWidget* view, QList<QToolBar*> replaced,
                         QToolBar* details, QSortFilterProxyModel* filter, HuesosActions actions)
    : m_replaced(replaced), m_actions(actions), m_details(details)
{
    auto* side = new QToolBar(window);
    m_side = side;
    side->setObjectName("huesosSidebar");
    side->setMovable(false);
    side->toggleViewAction()->setEnabled(false);
    side->setFixedWidth(210);
    side->setIconSize({25,25});
    side->setStyleSheet(R"(
        QToolBar#huesosSidebar { background:rgba(10,16,20,245); border-right:1px solid rgba(224,235,222,75); padding:12px 9px; spacing:7px; }
        QToolBar#huesosSidebar QToolButton { color:#E8EDE6; background:transparent; border:1px solid transparent; border-radius:12px; padding:11px 10px; text-align:left; }
        QToolBar#huesosSidebar QToolButton:hover { background:rgba(108,145,76,75); }
        QToolBar#huesosSidebar QToolButton:checked { background:rgba(72,132,75,125); border:1px solid #8CCB69; color:white; }
    )");
    window->addToolBar(Qt::LeftToolBarArea, side);

    auto* brand = new QWidget(side);
    auto* brandLayout = new QVBoxLayout(brand);
    brandLayout->setContentsMargins(0,8,0,16);
    brandLayout->setSpacing(2);
    auto* cube = new QLabel(brand);
    cube->setPixmap(cubeLogo().scaled(94,82,Qt::KeepAspectRatio,Qt::SmoothTransformation));
    cube->setAlignment(Qt::AlignCenter);
    auto* word = new QLabel("Minecraft",brand);
    word->setAlignment(Qt::AlignCenter);
    word->setStyleSheet("font-size:23px;font-weight:900;letter-spacing:0px;color:#F5F5EE;");
    brandLayout->addWidget(cube);
    brandLayout->addWidget(word);
    side->addWidget(brand);

    auto add = [side](const char* label,const char* icon) {
        auto* action=side->addAction(glyph(icon),"   "+ru(label));
        auto* b=static_cast<QToolButton*>(side->widgetForAction(action));
        b->setMinimumWidth(184); b->setMinimumHeight(43);
        b->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
        b->setCursor(Qt::PointingHandCursor);
        return action;
    };
    auto on=[window](QAction* a,std::function<void()> f){ QObject::connect(a,&QAction::triggered,window,f); };
    auto* pages=new QActionGroup(window);
    m_homeAction=add("Главная","home"); m_libraryAction=add("Сборки","cube");
    for(auto* a:{m_homeAction,m_libraryAction}){a->setCheckable(true);pages->addAction(a);}
    on(m_homeAction,[this]{showPage(0);}); on(m_libraryAction,[this]{showPage(1);});
    auto* mods=add("Моды","mod"); auto* packs=add("Ресурспаки","image");
    on(mods,[this]{openPage("mods");}); on(packs,[this]{openPage("resourcepacks");});
    m_instanceOnly={mods,packs};
    on(add("Настройки","gear"),[this]{m_actions.settings->trigger();});
    on(add("Профиль","user"),[this]{m_actions.accounts->trigger();});
    on(add("О лаунчере","info"),[this]{m_actions.about->trigger();});
    auto* spacer=new QWidget(side); spacer->setSizePolicy(QSizePolicy::Preferred,QSizePolicy::Expanding); side->addWidget(spacer);
    auto* footer=new QLabel("Minecraft Launcher\nv"+BuildConfig.printableVersionString(),side);
    footer->setAlignment(Qt::AlignCenter);
    footer->setStyleSheet("background:rgba(35,43,38,210);border:1px solid rgba(255,255,255,35);border-radius:12px;padding:10px;color:#C5CEC1;");
    side->addWidget(footer);

    m_home=new HuesosHome(window);
    auto* column=new QVBoxLayout(m_home);
    column->setContentsMargins(24,16,24,18);
    column->setSpacing(12);

    auto* top=new QHBoxLayout();
    auto* search=new QLineEdit(m_home);
    search->setPlaceholderText(ru("⌕  Поиск по сборкам, модам и новостям..."));
    search->setFixedWidth(355); search->setClearButtonEnabled(true);
    QObject::connect(search,&QLineEdit::textChanged,window,[filter](const QString& text){
        filter->setFilterCaseSensitivity(Qt::CaseInsensitive); filter->setFilterFixedString(text);
    });
    QObject::connect(search,&QLineEdit::returnPressed,window,[this]{showPage(1);});
    top->addWidget(search); top->addStretch();

    m_home->account=button(ru("👤  Войти в аккаунт  ⌄"),m_home);
    m_home->account->setMinimumWidth(190); m_home->account->setMinimumHeight(44);
    QObject::connect(m_home->account,&QPushButton::clicked,window,[this]{m_actions.accounts->trigger();});
    top->addWidget(m_home->account);
    column->addLayout(top);

    auto* hero=new QVBoxLayout();
    hero->setSpacing(2);
    auto* title=new QLabel("Minecraft",m_home);
    title->setObjectName("heroTitle");
    title->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    title->setMinimumHeight(75);
    auto* subtitle=new QLabel(ru("Создавай. Исследуй. Выживай."),m_home);
    subtitle->setObjectName("heroSubtitle");
    subtitle->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    hero->addWidget(title); hero->addWidget(subtitle);
    hero->setAlignment(Qt::AlignLeft);
    column->addLayout(hero);

    auto* playRow=new QHBoxLayout();
    m_home->play=button(ru("▶   ИГРАТЬ"),m_home);
    m_home->play->setObjectName("play"); m_home->play->setFixedSize(270,72);
    QObject::connect(m_home->play,&QPushButton::clicked,window,[this]{m_actions.launch->trigger();});
    m_home->version=button(ru("Выбрать сборку  ⌄"),m_home);
    m_home->version->setMinimumSize(220,52);
    auto* menu=new QMenu(m_home->version);
    QObject::connect(menu,&QMenu::aboutToShow,window,[this,menu]{
        menu->clear(); auto* list=APPLICATION->instances();
        for(int i=0;i<list->count();++i){
            const QString id=list->at(i)->id();
            auto* a=menu->addAction(list->at(i)->name());
            QObject::connect(a,&QAction::triggered,menu,[this,id]{m_actions.select(id);});
        }
    });
    m_home->version->setMenu(menu);
    QVBoxLayout* stats=nullptr;
    auto* system=card(m_home,ru("▣  Система"),stats);
    system->setMaximumWidth(245); system->setMinimumWidth(220);
    m_home->cpuText=new QLabel("CPU  --%",system);
    m_home->cpu=new QProgressBar(system);
    m_home->ramText=new QLabel("RAM  -- / -- GB",system);
    m_home->ram=new QProgressBar(system);
    for(auto* bar:{m_home->cpu,m_home->ram}) bar->setTextVisible(false);
    m_home->cpu->setStyleSheet("QProgressBar::chunk{background:#63B8E8;}");
    stats->addWidget(m_home->cpuText); stats->addWidget(m_home->cpu);
    stats->addWidget(m_home->ramText); stats->addWidget(m_home->ram);
    playRow->addWidget(m_home->play); playRow->addWidget(m_home->version);
    playRow->addStretch(1); playRow->addWidget(system);
    column->addLayout(playRow);
    m_home->state=new QLabel(m_home);
    m_home->state->setAlignment(Qt::AlignCenter);
    m_home->state->setStyleSheet("font-size:13px;color:#E4EBDD;background:rgba(9,15,18,110);border-radius:9px;padding:5px;");
    column->addWidget(m_home->state);

    auto* middle=new QHBoxLayout();
    QVBoxLayout* newsBody=nullptr;
    auto* news=card(m_home,ru("◀  Новости"),newsBody);
    auto* newsRow=new QHBoxLayout();
    auto* thumb=new QLabel(news);
    thumb->setMinimumSize(190,105); thumb->setMaximumWidth(225);
    thumb->setAlignment(Qt::AlignCenter);
    if(!m_home->background.isNull()){
        thumb->setPixmap(m_home->background.copy(m_home->background.width()/3,m_home->background.height()/3,
                        m_home->background.width()/3,m_home->background.height()/3)
                        .scaled(220,110,Qt::KeepAspectRatioByExpanding,Qt::SmoothTransformation));
    } else {
        thumb->setText("Minecraft"); thumb->setStyleSheet("background:#395A35;border-radius:10px;font-size:25px;font-weight:900;");
    }
    thumb->setStyleSheet(thumb->styleSheet()+"border-radius:10px;");
    auto* newsText=new QVBoxLayout();
    auto* newsTag=new QLabel(ru("MINECRAFT • ОБНОВЛЕНИЯ"),news);
    newsTag->setStyleSheet("color:#E9B75B;font-size:12px;font-weight:900;");
    auto* newsHeadline=new QLabel(ru("Добро пожаловать в Minecraft Launcher!"),news);
    newsHeadline->setStyleSheet("font-size:18px;font-weight:900;");
    auto* newsDesc=new QLabel(ru("Следи за новостями Minecraft и обновлениями своего лаунчера."),news);
    newsDesc->setWordWrap(true); newsDesc->setStyleSheet("color:#D3D9D0;font-size:13px;");
    newsText->addWidget(newsTag); newsText->addWidget(newsHeadline); newsText->addWidget(newsDesc); newsText->addStretch();
    newsRow->addWidget(thumb); newsRow->addLayout(newsText,1); newsBody->addLayout(newsRow);
    middle->addWidget(news,3);

    QVBoxLayout* quickBody=nullptr;
    auto* quick=card(m_home,ru("⚡  Быстрые действия"),quickBody);
    auto* grid=new QGridLayout(); grid->setSpacing(8);
    auto tile=[&](const char* label,const char* icon,int row,int col,std::function<void()> f){
        auto* b=new QToolButton(quick); b->setText(ru(label)); b->setIcon(glyph(icon));
        b->setIconSize({30,30}); b->setToolButtonStyle(Qt::ToolButtonTextUnderIcon);
        b->setMinimumHeight(58); b->setSizePolicy(QSizePolicy::Expanding,QSizePolicy::Preferred);
        b->setCursor(Qt::PointingHandCursor); QObject::connect(b,&QToolButton::clicked,window,f);
        grid->addWidget(b,row,col);
    };
    tile("Моды","mod",0,0,[this]{openPage("mods");});
    tile("Сборки","cube",0,1,[this]{showPage(1);});
    tile("Ресурспаки","image",1,0,[this]{openPage("resourcepacks");});
    tile("Настройки","gear",1,1,[this]{m_actions.settings->trigger();});
    quickBody->addLayout(grid); middle->addWidget(quick,2); column->addLayout(middle,2);

    auto* bottom=new QHBoxLayout();
    QVBoxLayout* buildsBody=nullptr;
    auto* mine=card(m_home,ru("▣  Мои сборки"),buildsBody);
    m_home->builds=new QHBoxLayout(); m_home->builds->setSpacing(9);
    buildsBody->addLayout(m_home->builds);
    auto* all=button(ru("Все сборки  →"),mine);
    QObject::connect(all,&QPushButton::clicked,window,[this]{showPage(1);});
    buildsBody->addWidget(all,0,Qt::AlignRight);
    bottom->addWidget(mine,1);
    auto* sign=new QLabel(ru("▣\nMINECRAFT\nLAUNCHER"),m_home);
    sign->setAlignment(Qt::AlignCenter); sign->setMinimumWidth(175);
    sign->setStyleSheet("background:rgba(54,39,27,225);border:2px solid #A17A43;border-radius:14px;color:#F3C16D;font-size:21px;font-weight:1000;font-style:italic;padding:10px;");
    bottom->addWidget(sign);
    column->addLayout(bottom,1);

    central->removeWidget(view);
    m_stack=new QStackedWidget();
    m_stack->addWidget(m_home); m_stack->addWidget(view); central->addWidget(m_stack);

    auto* timer=new QTimer(m_home);
    QObject::connect(timer,&QTimer::timeout,m_home,[this]{refreshStatus();});
    timer->start(2000);
    window->statusBar()->addPermanentWidget(new QLabel("Minecraft Launcher  "+BuildConfig.printableVersionString(),window));
    window->setMinimumSize(1200,700);
    m_homeAction->setChecked(true); showPage(0); setInstance(nullptr); applyVisualTheme(); refreshStatus();
}

void HuesosShell::showPage(int index)
{
    m_stack->setCurrentIndex(index);
    (index==0?m_homeAction:m_libraryAction)->setChecked(true);
    hideReplacedBars();
}
void HuesosShell::hideReplacedBars()
{
    for(auto* bar:m_replaced){bar->hide();bar->toggleViewAction()->setEnabled(false);}
    m_details->setVisible(m_stack->currentIndex()==1);
}
void HuesosShell::openPage(const QString& page)
{
    if(m_instance) APPLICATION->showInstanceWindow(m_instance,page);
}
void HuesosShell::refreshStatus()
{
    const QString selectedTheme = APPLICATION->settings()->get("ApplicationTheme").toString();
    if (selectedTheme != m_lastTheme) applyVisualTheme();
    const auto account=APPLICATION->accounts()->defaultAccount();
    m_home->account->setText(account?account->profileName()+ru("  ⌄"):ru("👤  Войти в аккаунт  ⌄"));
    m_home->account->setIcon(account?QIcon(account->getFace()):QIcon());
#ifdef Q_OS_WIN
    MEMORYSTATUSEX memory{}; memory.dwLength=sizeof(memory);
    if(GlobalMemoryStatusEx(&memory)){
        const double gb=1024.0*1024.0*1024.0;
        m_home->ram->setValue(int(memory.dwMemoryLoad));
        m_home->ramText->setText(QString("Использование RAM  %1 / %2 GB")
            .arg((memory.ullTotalPhys-memory.ullAvailPhys)/gb,0,'f',1).arg(memory.ullTotalPhys/gb,0,'f',1));
    }
    FILETIME idle,kernel,user;
    if(GetSystemTimes(&idle,&kernel,&user)){
        auto u=[](const FILETIME& t){return (quint64(t.dwHighDateTime)<<32)|t.dwLowDateTime;};
        const quint64 i=u(idle),total=u(kernel)+u(user);
        if(m_cpuTotal&&total>m_cpuTotal){
            const int load=int(100-100.0*(i-m_cpuIdle)/(total-m_cpuTotal));
            m_home->cpu->setValue(load);
            m_home->cpuText->setText(QString("Загрузка CPU  %1%").arg(load));
        }
        m_cpuIdle=i; m_cpuTotal=total;
    }
#else
    m_home->cpuText->setText(ru("CPU: недоступно"));
#endif
}
void HuesosShell::applyVisualTheme()
{
    m_lastTheme = APPLICATION->settings()->get("ApplicationTheme").toString();
    const bool red = (m_lastTheme == "miraculous");
    const QString sideStyle = red ? R"(
        QToolBar#huesosSidebar { background:rgba(65,13,24,238); border-right:1px solid rgba(255,120,135,100); padding:12px 9px; spacing:7px; }
        QToolBar#huesosSidebar QToolButton { color:#FFF1F2; background:transparent; border:1px solid transparent; border-radius:12px; padding:11px 10px; text-align:left; }
        QToolBar#huesosSidebar QToolButton:hover { background:rgba(230,55,78,100); }
        QToolBar#huesosSidebar QToolButton:checked { background:rgba(220,42,66,170); border:1px solid #FF8794; color:white; }
    )" : R"(
        QToolBar#huesosSidebar { background:rgba(25,43,65,225); border-right:1px solid rgba(220,235,255,75); padding:12px 9px; spacing:7px; }
        QToolBar#huesosSidebar QToolButton { color:#F0F5FC; background:transparent; border:1px solid transparent; border-radius:12px; padding:11px 10px; text-align:left; }
        QToolBar#huesosSidebar QToolButton:hover { background:rgba(108,145,190,75); }
        QToolBar#huesosSidebar QToolButton:checked { background:rgba(77,130,190,125); border:1px solid #9BC9FF; color:white; }
    )";
    m_side->setStyleSheet(sideStyle);

    const QString homeStyle = red ? R"(
        QWidget#huesosHome { color:#FFF3F3; font-family:"Segoe UI"; }
        QLabel { background:transparent; color:#FFF3F3; }
        QFrame#panel { background:rgba(67,17,28,205); border:1px solid rgba(255,130,145,85); border-radius:17px; }
        QLabel#sectionTitle { font-size:17px; font-weight:800; color:#FFF7F7; }
        QLineEdit { color:#FFF3F3; background:rgba(64,13,25,205); border:1px solid rgba(255,160,170,80); border-radius:18px; padding:10px 15px; selection-background-color:#F04455; }
        QPushButton { color:#FFF3F3; background:rgba(105,31,45,220); border:1px solid rgba(255,155,165,75); border-radius:11px; padding:9px 13px; }
        QPushButton:hover { background:rgba(180,40,62,235); border-color:#FF8B98; }
        QPushButton:disabled { color:#A78B90; background:rgba(48,22,28,190); border-color:#67303A; }
        QToolButton { color:#FFF3F3; background:rgba(105,31,45,220); border:1px solid rgba(255,155,165,75); border-radius:11px; padding:8px; }
        QToolButton:hover { background:rgba(180,40,62,235); border-color:#FF8B98; }
        QPushButton#play { color:white; background:rgba(210,34,58,245); border:2px solid #FF9AA5; border-radius:16px; font-size:25px; font-weight:900; padding:10px 30px; }
        QPushButton#play:hover { background:rgba(242,48,75,250); border-color:#FFD0D4; }
        QProgressBar { max-height:8px; border:0; border-radius:4px; background:rgba(255,210,215,45); }
        QProgressBar::chunk { border-radius:4px; background:#F04455; }
    )" : R"(
        QWidget#huesosHome { color:#F4F7FC; font-family:"Segoe UI"; }
        QLabel { background:transparent; color:#F4F7FC; }
        QFrame#panel { background:rgba(22,39,59,195); border:1px solid rgba(190,220,255,75); border-radius:17px; }
        QLabel#sectionTitle { font-size:17px; font-weight:800; color:#F7FAFF; }
        QLineEdit { color:#F4F7FC; background:rgba(20,36,58,205); border:1px solid rgba(220,235,255,65); border-radius:18px; padding:10px 15px; selection-background-color:#5E9FE8; }
        QPushButton { color:#F4F7FC; background:rgba(43,62,88,215); border:1px solid rgba(205,225,255,65); border-radius:11px; padding:9px 13px; }
        QPushButton:hover { background:rgba(65,104,150,235); border-color:#9BC9FF; }
        QPushButton:disabled { color:#8D9AAC; background:rgba(25,34,48,190); border-color:#46566B; }
        QToolButton { color:#F4F7FC; background:rgba(43,62,88,215); border:1px solid rgba(205,225,255,65); border-radius:11px; padding:8px; }
        QToolButton:hover { background:rgba(65,104,150,235); border-color:#9BC9FF; }
        QPushButton#play { color:white; background:rgba(48,91,145,238); border:2px solid #B8D8FF; border-radius:16px; font-size:25px; font-weight:900; padding:10px 30px; }
        QPushButton#play:hover { background:rgba(65,125,190,245); border-color:#E1F0FF; }
        QProgressBar { max-height:8px; border:0; border-radius:4px; background:rgba(220,230,255,45); }
        QProgressBar::chunk { border-radius:4px; background:#69A9F0; }
    )";
    m_home->setStyleSheet(homeStyle + (red ? QString(R"(
        QLabel#heroTitle { color:#FFF4F4; font-size:64px; font-weight:1000; letter-spacing:2px; }
        QLabel#heroSubtitle { color:#FFD7DC; font-size:19px; font-weight:800; }
    )") : QString(R"(
        QLabel#heroTitle { color:#F7FAFF; font-size:64px; font-weight:1000; letter-spacing:2px; }
        QLabel#heroSubtitle { color:#D8E8FF; font-size:19px; font-weight:800; }
    )")));
    m_home->setProperty("miraculousTheme", red);
    m_home->update();
}

void HuesosShell::setInstance(MinecraftInstance* instance)
{
    m_instance=instance;
    for(auto* a:m_instanceOnly) a->setEnabled(instance!=nullptr);
    m_home->play->setEnabled(instance&&instance->canLaunch()&&!instance->isRunning());
    m_home->version->setText(instance?versionLine(instance):ru("Выбрать сборку  ⌄"));
    m_home->state->setText(!instance?ru("Создайте или выберите сборку")
        :instance->name()+(instance->isRunning()?ru(" — запущена"):ru(" — готова к запуску")));
    refreshRecent();
}
void HuesosShell::refreshRecent()
{
    auto* row=m_home->builds;
    while(auto* item=row->takeAt(0)){if(auto* w=item->widget())w->deleteLater();delete item;}
    auto* list=APPLICATION->instances();
    QList<MinecraftInstance*> all;
    for(int i=0;i<list->count();++i) all<<list->at(i);
    std::sort(all.begin(),all.end(),[](auto* a,auto* b){return a->lastLaunch()>b->lastLaunch();});
    for(auto* instance:all.mid(0,3)){
        const QString id=instance->id();
        auto* item=new QFrame(m_home); item->setObjectName("panel");
        auto* line=new QHBoxLayout(item); line->setContentsMargins(8,7,8,7);
        auto* icon=button(QString(),item);
        icon->setIcon(APPLICATION->icons()->getIcon(instance->iconKey())); icon->setIconSize({42,42});
        icon->setFixedSize(58,58);
        QObject::connect(icon,&QPushButton::clicked,m_home,[this,id]{m_actions.select(id);});
        auto* text=new QLabel(instance->name()+"\n"+versionLine(instance).section(ru("  •  "),0,0),item);
        text->setStyleSheet("font-size:13px;font-weight:700;color:#F4F5EF;");
        text->setSizePolicy(QSizePolicy::Ignored,QSizePolicy::Preferred);
        auto* go=button(ru("▶"),item); go->setFixedSize(42,42);
        go->setEnabled(instance->canLaunch()&&!instance->isRunning());
        QObject::connect(go,&QPushButton::clicked,m_home,[this,id]{m_actions.select(id);m_actions.launch->trigger();});
        line->addWidget(icon); line->addWidget(text,1); line->addWidget(go);
        row->addWidget(item,1);
    }
    if(all.isEmpty()){
        auto* create=button(ru("+  Создать первую сборку"),m_home);
        QObject::connect(create,&QPushButton::clicked,m_home,[this]{m_actions.addInstance->trigger();});
        row->addWidget(create);
    }
}
