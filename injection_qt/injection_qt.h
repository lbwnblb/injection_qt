#pragma once

#include <QWidget>
#include <QLineEdit>
#include <QPushButton>
#include <QLabel>
#include <QTableWidget>

class InjectionWidget : public QWidget
{
    Q_OBJECT

public:
    explicit InjectionWidget(QWidget *parent = nullptr);
    ~InjectionWidget() = default;

private slots:
    void onBrowseFile();
    void onSearchProcess();
    void onInject();
    void onUnload();

private:
    void setupUI();
    void applyStyles();
    void findProcessByName(const QString &name);

    // 文件选择
    QLineEdit   *m_filePathEdit;
    QPushButton *m_browseBtn;

    // 进程查找
    QLineEdit    *m_processNameEdit;
    QPushButton  *m_searchBtn;
    QTableWidget *m_processTable;

    // 注入 / 卸载按钮
    QPushButton *m_injectBtn;
    QPushButton *m_unloadBtn;

    // 状态
    QLabel *m_statusLabel;
};
