#ifndef BASEVIRTUALTABLEMODEL_H
#define BASEVIRTUALTABLEMODEL_H

#include <QAbstractTableModel>
#include <QHash>
#include <QList>
#include <QStringList>
#include <QVariant>

#include "core-mvc-lib-global.h"

class CORE_MVC_LIB_EXPORT BaseVirtualTableModel : public QAbstractTableModel {
    Q_OBJECT
public:
    explicit BaseVirtualTableModel(QObject* parent = nullptr);
    ~BaseVirtualTableModel() override = default;

    // ── Контракт: геометрия колонок ──
    virtual int         baseColumnCount()    const = 0;
    virtual int         virtualColumnCount() const = 0;
    virtual QStringList columnHeaders()      const = 0;

    // ── Контракт: данные ──
    virtual int      entityCount() const = 0;
    virtual QVariant realData   (int row, int realColumn,    int role) const = 0;
    virtual QVariant virtualData(int row, int virtualColumn, int role) const = 0;

    // ── QAbstractTableModel ──
    int rowCount(const QModelIndex& parent = QModelIndex()) const override;
    int columnCount(const QModelIndex& parent = QModelIndex()) const override;
    QVariant data(const QModelIndex& index, int role = Qt::DisplayRole) const override;
    QVariant headerData(int section, Qt::Orientation orientation,
                        int role = Qt::DisplayRole) const override;
    Qt::ItemFlags flags(const QModelIndex& index) const override;

    // ── Редактирование и состояние изменений (симметрично BaseSqlRelationalTableModel) ──
    bool is_editable() const { return m_isEditable; }
    void set_editable(bool editable = false) { m_isEditable = editable; }

    bool is_modified() const { return m_isModified; }
    void set_modified(bool modified = false);

    // ── Утилиты колонок ──
    bool isVirtualColumn(int column) const;
    int  virtualColumnIndex(int column) const;
    int  virtualColumnAbsoluteIndex(int virtualColumn) const;

    // ── Индекс entityId → row ──
    int  findRowById(int entityId) const;
    void rebuildIdIndex(const QList<int>& orderedIds);
    void clearIdIndex();

    // ── Точечное уведомление об изменении виртуального поля ──
    void emitVirtualDataChanged(int entityId, int virtualColumn);

public slots:
    virtual bool save() { set_modified(false); emit saved(); return true; }

signals:
    void modified(bool isModified);
    void saved();
    void view_repaint();
    void view_repaint(int row, int col);

protected:
    QHash<int, int> m_idToRow;
    bool m_isEditable = true;
    bool m_isModified = false;
};

#endif // BASEVIRTUALTABLEMODEL_H
