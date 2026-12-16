#include "MenuCornerWidget.h"
#include "ui_menu_corner_widget.h"

#include <QMenuBar>
#include "IconManager.h"

MenuCornerWidget::MenuCornerWidget(QWidget *parent) :
    QWidget(parent),
    ui(new Ui::menu_corner_widget)
{
    ui->setupUi(this);

    this->set_pb_connection_visible(false);

    this->ui->le_auth_user->setDisabled(true);
    this->ui->l_logo->setPixmap(IconManager::applicationLogo());
    this->ui->l_logo->setVisible(false);

    this->ui->tb_logout->setIconSize(ICON_SIZE_24);
    this->ui->tb_logout->setIcon(ICON_LOGOUT);

    this->ui->pb_connection->setMinimumWidth(ICON_SIZE_24.width() + 12);
    this->ui->tb_logout->setMinimumWidth(ICON_SIZE_24.width() + 12);

    connect(this->ui->tb_logout, &QToolButton::clicked, this, &MenuCornerWidget::logout);
}

MenuCornerWidget::~MenuCornerWidget() {
    delete ui;
}

void MenuCornerWidget::set_auth_user(QString auth_user_str) {
    this->ui->le_auth_user->setText(auth_user_str);
    relayoutParentMenuBar();
}

void MenuCornerWidget::set_pb_connection_visible(bool visible) {
    this->ui->pb_connection->setVisible(visible);
    relayoutParentMenuBar();
}

ConnectionButton *MenuCornerWidget::get_pb_connection() {
    return this->ui->pb_connection;
}

QSize MenuCornerWidget::sizeHint() const {
    if (layout()) {
        layout()->activate();
        return layout()->sizeHint();
    }
    return QWidget::sizeHint();
}

void MenuCornerWidget::showEvent(QShowEvent* event)
{
    QWidget::showEvent(event);
    relayoutParentMenuBar();
}

void MenuCornerWidget::relayoutParentMenuBar() {
    if (layout()) {
        layout()->invalidate();
        layout()->activate();
    }
    updateGeometry();
    adjustSize();

    if (auto* menuBar = qobject_cast<QMenuBar*>(parentWidget())) {
        // Принудительно заставляем QMenuBar пересчитать прямоугольник cornerWidget
        menuBar->setCornerWidget(this, Qt::TopRightCorner);
        menuBar->updateGeometry();
    }
}
