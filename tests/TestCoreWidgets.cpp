#include "TestCoreWidgets.h"

#include <QCheckBox>
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QSpinBox>
#include <QStandardItemModel>
#include <QToolButton>

#include <core-widgets-lib/DetailListWidget.h>
#include <core-widgets-lib/DynamicListPanel.h>
#include <core-widgets-lib/DynamicListWidget.h>
#include <core-widgets-lib/MultiSelectWidget.h>
#include <core-widgets-lib/UniversalFormWidget.h>

void TestCoreWidgets::testDetailListWidget()
{
    QStandardItemModel model(3, 2);
    model.setData(model.index(0, 0), 101); model.setData(model.index(0, 1), QStringLiteral("Тест 1"));
    model.setData(model.index(1, 0), 202); model.setData(model.index(1, 1), QStringLiteral("Тест 2"));
    model.setData(model.index(2, 0), 303); model.setData(model.index(2, 1), QStringLiteral("Тест 3"));

    DetailListWidget widget(QStringLiteral("TestDetailSplitter"));
    widget.setModel(&model, [](int row, const QModelIndex&) -> QWidget* {
        auto* lbl = new QLabel(QStringLiteral("Panel_%1").arg(row));
        return lbl;
    }, 0, 1);

    widget.updatePanels();
    QCOMPARE(widget.currentRow(), 0);
    QCOMPARE(qobject_cast<QLabel*>(widget.currentPanel())->text(), QStringLiteral("Panel_0"));

    // Переключение строки и проверка сигналов currentRowChanged / currentRowIdChanged
    QSignalSpy rowSpy(&widget, &DetailListWidget::currentRowChanged);
    QSignalSpy idSpy(&widget, &DetailListWidget::currentRowIdChanged);

    widget.setCurrentRow(2);
    QCOMPARE(widget.currentRow(), 2);
    QCOMPARE(qobject_cast<QLabel*>(widget.currentPanel())->text(), QStringLiteral("Panel_2"));
    QCOMPARE(rowSpy.count(), 1);
    QCOMPARE(rowSpy.last().at(0).toInt(), 2);
    QCOMPARE(idSpy.count(), 1);
    QCOMPARE(idSpy.last().at(0).toInt(), 303);

    // Проверка триггеров запуска/повтора
    QSignalSpy repeatSpy(&widget, &DetailListWidget::runTestRefreshSequenceRequested);
    QSignalSpy startSpy(&widget, &DetailListWidget::runFromTestRequested);

    widget.triggerRepeat();
    widget.triggerStartFrom();
    QCOMPARE(repeatSpy.count(), 1);
    QCOMPARE(repeatSpy.last().at(0).toInt(), 303);
    QCOMPARE(startSpy.count(), 1);
    QCOMPARE(startSpy.last().at(0).toInt(), 303);

    // Удаление панели и очистка
    widget.removePanel(1);
    widget.clearPanels();
    QCOMPARE(widget.currentRow(), -1);
}

void TestCoreWidgets::testDynamicListWidgetAndPanel()
{
    DynamicListPanel panel;
    QCOMPARE(panel.items().size(), 0);

    QSignalSpy changedSpy(&panel, &DynamicListPanel::itemsChanged);
    panel.setItems({QStringLiteral("Элемент A"), QStringLiteral("Элемент B"), QStringLiteral("Элемент C")});
    QCOMPARE(changedSpy.count(), 1);
    QCOMPARE(panel.items(), QStringList({QStringLiteral("Элемент A"), QStringLiteral("Элемент B"), QStringLiteral("Элемент C")}));
    QCOMPARE(panel.listWidget()->count(), 3);

    // При отсутствии выделения кнопки редактирования и удаления отключены
    auto buttons = panel.findChildren<QToolButton*>();
    QCOMPARE(buttons.size(), 3); // add, edit, remove
    QVERIFY(buttons[0]->isEnabled());
    QVERIFY(!buttons[1]->isEnabled());
    QVERIFY(!buttons[2]->isEnabled());

    // Выбираем элемент — кнопки должны активироваться
    panel.listWidget()->setCurrentRow(1);
    QVERIFY(buttons[1]->isEnabled());
    QVERIFY(buttons[2]->isEnabled());

    // Очистка списка
    panel.clear();
    QCOMPARE(panel.items().size(), 0);
}

void TestCoreWidgets::testMultiSelectWidget()
{
    MultiSelectWidget widget;
    QMap<int, QString> available;
    available.insert(1, QStringLiteral("Канал P"));
    available.insert(2, QStringLiteral("Канал T"));
    available.insert(3, QStringLiteral("Канал Q"));

    widget.setItems(available);
    QVERIFY(widget.selectedIds().isEmpty());

    // Программный выбор элементов (включая несуществующий id=99, который должен отфильтроваться)
    QSignalSpy selSpy(&widget, &MultiSelectWidget::selectionChanged);
    widget.setSelectedIds({1, 3, 99});
    QCOMPARE(selSpy.count(), 1);

    QVector<int> selected = widget.selectedIds();
    std::sort(selected.begin(), selected.end());
    QCOMPARE(selected, QVector<int>({1, 3}));

    // Проверяем, что создались 2 чипса (QToolButton есть только внутри чипсов)
    auto chipBtns = widget.findChildren<QToolButton*>();
    QCOMPARE(chipBtns.size(), 2);

    // Нажимаем кнопку удаления на первом чипсе -> должен остаться 1 выбранный элемент
    chipBtns.first()->click();
    QCOMPARE(widget.selectedIds().size(), 1);

    // Обновление справочника доступных элементов удаляет из выбора исчезнувшие ID
    QMap<int, QString> reduced;
    reduced.insert(2, QStringLiteral("Канал T"));
    widget.setItems(reduced);
    QVERIFY(widget.selectedIds().isEmpty());
}

void TestCoreWidgets::testUniversalFormWidget()
{
    QStandardItemModel model(2, 6);
    model.setData(model.index(0, 0), QStringLiteral("Датчик 1"), Qt::DisplayRole);
    model.setData(model.index(0, 1), 15, Qt::EditRole);
    model.setData(model.index(0, 2), 3.75, Qt::EditRole);
    model.setData(model.index(0, 3), 1, Qt::EditRole);
    model.setData(model.index(0, 4), QStringLiteral("TCP"), Qt::EditRole);
    model.setData(model.index(0, 5), QStringLiteral("Статус ОК"), Qt::DisplayRole);

    model.setData(model.index(1, 0), QStringLiteral("Датчик 2"), Qt::DisplayRole);
    model.setData(model.index(1, 1), 42, Qt::EditRole);
    model.setData(model.index(1, 2), 9.50, Qt::EditRole);
    model.setData(model.index(1, 3), 0, Qt::EditRole);
    model.setData(model.index(1, 4), QStringLiteral("RTU"), Qt::EditRole);
    model.setData(model.index(1, 5), QStringLiteral("Ошибка"), Qt::DisplayRole);

    UniversalFormWidget form;
    form.setModel(&model);

    QVector<UniversalFormWidget::ColumnSetup> cols = {
        {0, QStringLiteral("Имя"),       UniversalFormWidget::ReadOnlyLineEdit, true},
        {1, QStringLiteral("Адрес"),     UniversalFormWidget::SpinBox,          true, 0, 255},
        {2, QStringLiteral("Порог"),     UniversalFormWidget::DoubleSpinBox,    true, 0, 100, 2, 0.5},
        {3, QStringLiteral("Включён"),   UniversalFormWidget::CheckBox,         true},
        {4, QStringLiteral("Протокол"),  UniversalFormWidget::ComboBox,         true},
        {5, QStringLiteral("Состояние"), UniversalFormWidget::IconLabel,        true}
    };
    form.setupColumns(cols);

    // Выбираем строку 0 и проверяем заполнение всех типов редакторов
    form.setCurrentRow(0);
    QCOMPARE(form.currentRow(), 0);

    auto* le   = form.findChild<QLineEdit*>();
    auto* sb   = form.findChild<QSpinBox*>();
    auto* dsb  = form.findChild<QDoubleSpinBox*>();
    auto* cb   = form.findChild<QCheckBox*>();
    auto* cmb  = form.findChild<QComboBox*>();

    QVERIFY(le && sb && dsb && cb && cmb);
    QCOMPARE(le->text(), QStringLiteral("Датчик 1"));
    QCOMPARE(sb->value(), 15);
    QVERIFY(std::abs(dsb->value() - 3.75) < 1e-4);
    QCOMPARE(cb->isChecked(), true);
    QCOMPARE(cmb->currentText(), QStringLiteral("TCP"));

    // Изменение значения в QSpinBox / QCheckBox сразу записывается в модель
    sb->setValue(99);
    cb->setChecked(false);
    QCOMPARE(model.data(model.index(0, 1), Qt::EditRole).toInt(), 99);
    QCOMPARE(model.data(model.index(0, 3), Qt::EditRole).toInt(), 0);

    // Переключение на строку 1
    form.setCurrentRow(1);
    QCOMPARE(le->text(), QStringLiteral("Датчик 2"));
    QCOMPARE(sb->value(), 42);
    QCOMPARE(cb->isChecked(), false);
    QCOMPARE(cmb->currentText(), QStringLiteral("RTU"));

    // Управление видимостью колонки
    QVERIFY(form.isColumnVisible(1));
    form.setColumnVisible(1, false);
    QVERIFY(!form.isColumnVisible(1));
}
