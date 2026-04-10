#include "injection_qt.h"

#include <QApplication>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGroupBox>
#include <QHeaderView>
#include <QFileDialog>
#include <QMessageBox>
#include <QFont>
#include <QStyle>
#include <QClipboard>

#ifdef Q_OS_WIN
#include <windows.h>
#include <tlhelp32.h>
#include <psapi.h>
#pragma comment(lib, "psapi.lib")
#endif

// ======================== 构造函数 ========================
InjectionWidget::InjectionWidget(QWidget *parent)
    : QWidget(parent)
{
    setupUI();
    applyStyles();
    setFixedSize(750, 480);
    setWindowTitle(QStringLiteral("辅助工具"));
}

// ======================== 界面搭建 ========================
void InjectionWidget::setupUI()
{
    auto *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(20, 15, 20, 15);
    mainLayout->setSpacing(12);

    // -------- 标题 --------
    auto *titleLabel = new QLabel(QStringLiteral("辅助工具"));
    titleLabel->setObjectName("titleLabel");
    titleLabel->setAlignment(Qt::AlignCenter);
    mainLayout->addWidget(titleLabel);

    // -------- 第一行: 文件选择 --------
    auto *fileGroup = new QGroupBox(QStringLiteral("选择 DLL 文件"));
    fileGroup->setObjectName("fileGroup");
    auto *fileLayout = new QHBoxLayout(fileGroup);
    fileLayout->setContentsMargins(12, 20, 12, 12);

    m_filePathEdit = new QLineEdit;
    m_filePathEdit->setPlaceholderText(QStringLiteral("请选择要注入的 DLL 文件路径..."));
    m_filePathEdit->setReadOnly(true);
    m_filePathEdit->setMinimumHeight(32);

    m_browseBtn = new QPushButton(QStringLiteral("浏览..."));
    m_browseBtn->setObjectName("browseBtn");
    m_browseBtn->setMinimumHeight(32);
    m_browseBtn->setFixedWidth(90);

    fileLayout->addWidget(m_filePathEdit);
    fileLayout->addWidget(m_browseBtn);
    mainLayout->addWidget(fileGroup);

    // -------- 第二行: 进程查找 --------
    auto *processGroup = new QGroupBox(QStringLiteral("查找目标进程"));
    processGroup->setObjectName("processGroup");
    auto *processLayout = new QVBoxLayout(processGroup);
    processLayout->setContentsMargins(12, 20, 12, 12);
    processLayout->setSpacing(8);

    auto *searchLayout = new QHBoxLayout;
    m_processNameEdit = new QLineEdit;
    m_processNameEdit->setPlaceholderText(QStringLiteral("输入进程名称，例如: notepad.exe"));
    m_processNameEdit->setMinimumHeight(32);

    m_searchBtn = new QPushButton(QStringLiteral("搜索"));
    m_searchBtn->setObjectName("searchBtn");
    m_searchBtn->setMinimumHeight(32);
    m_searchBtn->setFixedWidth(90);

    m_copyBtn = new QPushButton(QStringLiteral("复制"));
    m_copyBtn->setObjectName("copyBtn");
    m_copyBtn->setMinimumHeight(32);
    m_copyBtn->setFixedWidth(90);

    m_copyPidBtn = new QPushButton(QStringLiteral("复制PID"));
    m_copyPidBtn->setObjectName("copyPidBtn");
    m_copyPidBtn->setMinimumHeight(32);
    m_copyPidBtn->setFixedWidth(90);

    searchLayout->addWidget(m_processNameEdit);
    searchLayout->addWidget(m_searchBtn);
    searchLayout->addWidget(m_copyBtn);
    searchLayout->addWidget(m_copyPidBtn);
    processLayout->addLayout(searchLayout);

    // 进程结果表
    m_processTable = new QTableWidget(0, 3);
    m_processTable->setHorizontalHeaderLabels({
        QStringLiteral("PID"),
        QStringLiteral("进程名称"),
        QStringLiteral("线程数")
    });
    m_processTable->horizontalHeader()->setStretchLastSection(true);
    m_processTable->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    m_processTable->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
    m_processTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_processTable->setSelectionMode(QAbstractItemView::SingleSelection);
    m_processTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_processTable->setAlternatingRowColors(true);
    m_processTable->verticalHeader()->setVisible(false);
    m_processTable->setMinimumHeight(140);

    processLayout->addWidget(m_processTable);
    mainLayout->addWidget(processGroup);

    // -------- 底部: 注入/卸载按钮 + 状态栏 --------
    auto *bottomLayout = new QHBoxLayout;

    m_statusLabel = new QLabel(QStringLiteral("就绪"));
    m_statusLabel->setObjectName("statusLabel");

    m_injectBtn = new QPushButton(QStringLiteral("注入 DLL"));
    m_injectBtn->setObjectName("injectBtn");
    m_injectBtn->setMinimumHeight(36);
    m_injectBtn->setFixedWidth(130);

    m_unloadBtn = new QPushButton(QStringLiteral("卸载 DLL"));
    m_unloadBtn->setObjectName("unloadBtn");
    m_unloadBtn->setMinimumHeight(36);
    m_unloadBtn->setFixedWidth(130);

    bottomLayout->addWidget(m_statusLabel, 1);
    bottomLayout->addWidget(m_unloadBtn);
    bottomLayout->addWidget(m_injectBtn);
    mainLayout->addLayout(bottomLayout);

    // -------- 信号连接 --------
    connect(m_browseBtn,  &QPushButton::clicked, this, &InjectionWidget::onBrowseFile);
    connect(m_searchBtn,  &QPushButton::clicked, this, &InjectionWidget::onSearchProcess);
    connect(m_copyBtn,    &QPushButton::clicked, this, &InjectionWidget::onCopyProcessInfo);
    connect(m_copyPidBtn, &QPushButton::clicked, this, &InjectionWidget::onCopyPid);
    connect(m_injectBtn,  &QPushButton::clicked, this, &InjectionWidget::onInject);
    connect(m_unloadBtn,  &QPushButton::clicked, this, &InjectionWidget::onUnload);

    // 回车也能搜索
    connect(m_processNameEdit, &QLineEdit::returnPressed, this, &InjectionWidget::onSearchProcess);
}

// ======================== 样式表 ========================
void InjectionWidget::applyStyles()
{
    setStyleSheet(R"(
        QWidget {
            background-color: #1e1e2e;
            color: #cdd6f4;
            font-family: "Microsoft YaHei", "Segoe UI", sans-serif;
            font-size: 13px;
        }

        #titleLabel {
            font-size: 20px;
            font-weight: bold;
            color: #89b4fa;
            padding: 4px;
        }

        QGroupBox {
            border: 1px solid #45475a;
            border-radius: 8px;
            margin-top: 10px;
            padding-top: 10px;
            font-weight: bold;
            color: #a6adc8;
        }
        QGroupBox::title {
            subcontrol-origin: margin;
            left: 14px;
            padding: 0 6px;
        }

        QLineEdit {
            background-color: #313244;
            border: 1px solid #45475a;
            border-radius: 6px;
            padding: 4px 10px;
            color: #cdd6f4;
            selection-background-color: #89b4fa;
        }
        QLineEdit:focus {
            border-color: #89b4fa;
        }

        QPushButton {
            background-color: #45475a;
            border: 1px solid #585b70;
            border-radius: 6px;
            padding: 4px 16px;
            color: #cdd6f4;
            font-weight: bold;
        }
        QPushButton:hover {
            background-color: #585b70;
            border-color: #89b4fa;
        }
        QPushButton:pressed {
            background-color: #313244;
        }

        #injectBtn {
            background-color: #89b4fa;
            color: #1e1e2e;
            border: none;
            font-size: 14px;
        }
        #injectBtn:hover {
            background-color: #74c7ec;
        }
        #injectBtn:pressed {
            background-color: #89dceb;
        }

        #unloadBtn {
            background-color: #f38ba8;
            color: #1e1e2e;
            border: none;
            font-size: 14px;
        }
        #unloadBtn:hover {
            background-color: #eba0ac;
        }
        #unloadBtn:pressed {
            background-color: #f5c2e7;
        }

        QTableWidget {
            background-color: #313244;
            border: 1px solid #45475a;
            border-radius: 6px;
            gridline-color: #45475a;
            selection-background-color: #45475a;
            alternate-background-color: #2a2a3c;
        }
        QHeaderView::section {
            background-color: #1e1e2e;
            color: #89b4fa;
            border: none;
            border-bottom: 2px solid #45475a;
            padding: 6px;
            font-weight: bold;
        }

        #statusLabel {
            color: #6c7086;
            font-size: 12px;
            padding-left: 4px;
        }
    )");
}

// ======================== 文件浏览 ========================
void InjectionWidget::onBrowseFile()
{
    QString filePath = QFileDialog::getOpenFileName(
        this,
        QStringLiteral("选择 DLL 文件"),
        QString(),
        QStringLiteral("DLL 文件 (*.dll);;所有文件 (*.*)")
    );

    if (!filePath.isEmpty()) {
        m_filePathEdit->setText(filePath);
        m_statusLabel->setText(QStringLiteral("已选择文件: %1").arg(QFileInfo(filePath).fileName()));
    }
}

// ======================== 进程搜索 ========================
void InjectionWidget::onSearchProcess()
{
    QString name = m_processNameEdit->text().trimmed();
    if (name.isEmpty()) {
        QMessageBox::warning(this, QStringLiteral("提示"), QStringLiteral("请输入进程名称！"));
        return;
    }

    m_processTable->setRowCount(0);
    findProcessByName(name);

    if (m_processTable->rowCount() == 0) {
        m_statusLabel->setText(QStringLiteral("未找到匹配的进程: %1").arg(name));
    } else {
        m_statusLabel->setText(QStringLiteral("找到 %1 个匹配进程").arg(m_processTable->rowCount()));
        m_processTable->selectRow(0);
    }
}

// ======================== 复制进程信息 ========================
void InjectionWidget::onCopyProcessInfo()
{
    int currentRow = m_processTable->currentRow();
    if (currentRow < 0) {
        QMessageBox::warning(this, QStringLiteral("提示"), QStringLiteral("请先选择一个进程！"));
        return;
    }

    QString pid = m_processTable->item(currentRow, 0)->text();
    QString procName = m_processTable->item(currentRow, 1)->text();
    QString text = QStringLiteral("进程名称: %1\n进程ID: %2").arg(procName).arg(pid);

    QClipboard *clipboard = QApplication::clipboard();
    clipboard->setText(text);

    m_statusLabel->setText(QStringLiteral("已复制: %1 (PID: %2)").arg(procName).arg(pid));
}

// ======================== 复制PID ========================
void InjectionWidget::onCopyPid()
{
    int currentRow = m_processTable->currentRow();
    if (currentRow < 0) {
        QMessageBox::warning(this, QStringLiteral("提示"), QStringLiteral("请先选择一个进程！"));
        return;
    }

    QString pid = m_processTable->item(currentRow, 0)->text();

    QClipboard *clipboard = QApplication::clipboard();
    clipboard->setText(pid);

    m_statusLabel->setText(QStringLiteral("已复制PID: %1").arg(pid));
}

// ======================== 查找进程（跨平台） ========================
void InjectionWidget::findProcessByName(const QString &name)
{
#ifdef Q_OS_WIN
    // Windows: 使用 ToolHelp API 枚举进程
    HANDLE hSnapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (hSnapshot == INVALID_HANDLE_VALUE)
        return;

    PROCESSENTRY32W pe32;
    pe32.dwSize = sizeof(PROCESSENTRY32W);

    if (Process32FirstW(hSnapshot, &pe32)) {
        do {
            QString procName = QString::fromWCharArray(pe32.szExeFile);
            if (procName.contains(name, Qt::CaseInsensitive)) {
                int row = m_processTable->rowCount();
                m_processTable->insertRow(row);

                auto *pidItem    = new QTableWidgetItem(QString::number(static_cast<qulonglong>(pe32.th32ProcessID)));
                auto *nameItem   = new QTableWidgetItem(procName);
                auto *threadItem = new QTableWidgetItem(QString::number(static_cast<qulonglong>(pe32.cntThreads)));

                pidItem->setTextAlignment(Qt::AlignCenter);
                threadItem->setTextAlignment(Qt::AlignCenter);

                m_processTable->setItem(row, 0, pidItem);
                m_processTable->setItem(row, 1, nameItem);
                m_processTable->setItem(row, 2, threadItem);
            }
        } while (Process32NextW(hSnapshot, &pe32));
    }

    CloseHandle(hSnapshot);

#else
    // Linux / macOS: 使用 /proc 文件系统 或 ps 命令
    QProcess proc;
    proc.start("ps", QStringList() << "-eo" << "pid,comm,nlwp" << "--no-headers");
    proc.waitForFinished(3000);

    QString output = proc.readAllStandardOutput();
    QStringList lines = output.split('\n', Qt::SkipEmptyParts);

    for (const QString &line : lines) {
        QStringList parts = line.trimmed().split(QRegularExpression("\\s+"));
        if (parts.size() >= 2) {
            QString pid      = parts[0];
            QString procName = parts[1];
            QString threads  = parts.size() >= 3 ? parts[2] : "N/A";

            if (procName.contains(name, Qt::CaseInsensitive)) {
                int row = m_processTable->rowCount();
                m_processTable->insertRow(row);

                auto *pidItem    = new QTableWidgetItem(pid);
                auto *nameItem   = new QTableWidgetItem(procName);
                auto *threadItem = new QTableWidgetItem(threads);

                pidItem->setTextAlignment(Qt::AlignCenter);
                threadItem->setTextAlignment(Qt::AlignCenter);

                m_processTable->setItem(row, 0, pidItem);
                m_processTable->setItem(row, 1, nameItem);
                m_processTable->setItem(row, 2, threadItem);
            }
        }
    }
#endif
}

// ======================== 注入操作 ========================
void InjectionWidget::onInject()
{
    // 检查 DLL 路径
    QString dllPath = m_filePathEdit->text().trimmed();
    if (dllPath.isEmpty()) {
        QMessageBox::warning(this, QStringLiteral("错误"), QStringLiteral("请先选择 DLL 文件！"));
        return;
    }

    // 检查选中的进程
    int currentRow = m_processTable->currentRow();
    if (currentRow < 0) {
        QMessageBox::warning(this, QStringLiteral("错误"), QStringLiteral("请先搜索并选择目标进程！"));
        return;
    }

    QString pidStr = m_processTable->item(currentRow, 0)->text();
    QString procName = m_processTable->item(currentRow, 1)->text();
    bool ok = false;
    DWORD pid = static_cast<DWORD>(pidStr.toULongLong(&ok));
    if (!ok || pid == 0) {
        QMessageBox::warning(this, QStringLiteral("错误"), QStringLiteral("无效的进程 ID！"));
        return;
    }

#ifdef Q_OS_WIN
    // ---- Windows DLL 注入 (远程线程) ----

    // 1. 打开目标进程
    HANDLE hProcess = OpenProcess(
        PROCESS_CREATE_THREAD | PROCESS_QUERY_INFORMATION |
        PROCESS_VM_OPERATION  | PROCESS_VM_WRITE | PROCESS_VM_READ,
        FALSE, pid
    );

    if (!hProcess) {
        m_statusLabel->setText(QStringLiteral("无法打开进程 (错误码: %1)").arg(GetLastError()));
        QMessageBox::critical(this, QStringLiteral("失败"),
            QStringLiteral("无法打开进程 %1 (PID: %2)\n请以管理员权限运行！")
                .arg(procName).arg(pid));
        return;
    }

    // 2. 在目标进程分配内存写入 DLL 路径
    std::wstring wDllPath = dllPath.toStdWString();
    SIZE_T allocSize = (wDllPath.size() + 1) * sizeof(wchar_t);

    LPVOID pRemoteMem = VirtualAllocEx(hProcess, nullptr, allocSize,
                                        MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
    if (!pRemoteMem) {
        m_statusLabel->setText(QStringLiteral("内存分配失败"));
        CloseHandle(hProcess);
        return;
    }

    // 3. 写入 DLL 路径字符串
    if (!WriteProcessMemory(hProcess, pRemoteMem, wDllPath.c_str(), allocSize, nullptr)) {
        m_statusLabel->setText(QStringLiteral("写入内存失败"));
        VirtualFreeEx(hProcess, pRemoteMem, 0, MEM_RELEASE);
        CloseHandle(hProcess);
        return;
    }

    // 4. 获取 LoadLibraryW 地址并创建远程线程
    HMODULE hKernel32 = GetModuleHandleW(L"kernel32.dll");
    FARPROC pLoadLibrary = GetProcAddress(hKernel32, "LoadLibraryW");

    HANDLE hThread = CreateRemoteThread(hProcess, nullptr, 0,
        (LPTHREAD_START_ROUTINE)pLoadLibrary, pRemoteMem, 0, nullptr);

    if (!hThread) {
        m_statusLabel->setText(QStringLiteral("创建远程线程失败 (错误码: %1)").arg(GetLastError()));
        VirtualFreeEx(hProcess, pRemoteMem, 0, MEM_RELEASE);
        CloseHandle(hProcess);
        return;
    }

    // 5. 等待注入完成
    WaitForSingleObject(hThread, 5000);

    // 6. 清理
    VirtualFreeEx(hProcess, pRemoteMem, 0, MEM_RELEASE);
    CloseHandle(hThread);
    CloseHandle(hProcess);

    m_statusLabel->setText(QStringLiteral("注入成功！DLL 已注入到 %1 (PID: %2)")
        .arg(procName).arg(pid));

    QMessageBox::information(this, QStringLiteral("成功"),
        QStringLiteral("DLL 已成功注入到进程 %1 (PID: %2)")
            .arg(procName).arg(pid));

#else
    // Linux/macOS 不支持此类注入
    Q_UNUSED(pid)
    QMessageBox::information(this, QStringLiteral("提示"),
        QStringLiteral("DLL 注入仅支持 Windows 平台。\n"
                        "选择的文件: %1\n目标进程: %2 (PID: %3)")
            .arg(dllPath, procName, pidStr));
    m_statusLabel->setText(QStringLiteral("仅 Windows 支持注入操作"));
#endif
}

// ======================== 卸载操作 ========================
void InjectionWidget::onUnload()
{
    // 检查 DLL 路径
    QString dllPath = m_filePathEdit->text().trimmed();
    if (dllPath.isEmpty()) {
        QMessageBox::warning(this, QStringLiteral("错误"), QStringLiteral("请先选择要卸载的 DLL 文件！"));
        return;
    }

    // 检查选中的进程
    int currentRow = m_processTable->currentRow();
    if (currentRow < 0) {
        QMessageBox::warning(this, QStringLiteral("错误"), QStringLiteral("请先搜索并选择目标进程！"));
        return;
    }

    QString pidStr = m_processTable->item(currentRow, 0)->text();
    QString procName = m_processTable->item(currentRow, 1)->text();
    bool ok = false;
    DWORD pid = static_cast<DWORD>(pidStr.toULongLong(&ok));
    if (!ok || pid == 0) {
        QMessageBox::warning(this, QStringLiteral("错误"), QStringLiteral("无效的进程 ID！"));
        return;
    }

#ifdef Q_OS_WIN
    // 获取 DLL 文件名（不含路径）
    QString dllFileName = QFileInfo(dllPath).fileName();

    // 1. 在目标进程中查找已加载的 DLL 模块
    HANDLE hSnapshot = CreateToolhelp32Snapshot(TH32CS_SNAPMODULE | TH32CS_SNAPMODULE32, pid);
    if (hSnapshot == INVALID_HANDLE_VALUE) {
        m_statusLabel->setText(QStringLiteral("无法获取模块快照 (错误码: %1)").arg(GetLastError()));
        QMessageBox::critical(this, QStringLiteral("失败"),
            QStringLiteral("无法获取进程 %1 的模块列表\n请以管理员权限运行！").arg(procName));
        return;
    }

    MODULEENTRY32W me32;
    me32.dwSize = sizeof(MODULEENTRY32W);

    HMODULE hTargetModule = nullptr;

    if (Module32FirstW(hSnapshot, &me32)) {
        do {
            QString modName = QString::fromWCharArray(me32.szModule);
            if (modName.compare(dllFileName, Qt::CaseInsensitive) == 0) {
                hTargetModule = me32.hModule;
                break;
            }
        } while (Module32NextW(hSnapshot, &me32));
    }

    CloseHandle(hSnapshot);

    if (!hTargetModule) {
        m_statusLabel->setText(QStringLiteral("未在进程中找到该 DLL"));
        QMessageBox::warning(this, QStringLiteral("提示"),
            QStringLiteral("在进程 %1 中未找到 %2\n该 DLL 可能未被注入。")
                .arg(procName, dllFileName));
        return;
    }

    // 2. 打开目标进程
    HANDLE hProcess = OpenProcess(
        PROCESS_CREATE_THREAD | PROCESS_QUERY_INFORMATION |
        PROCESS_VM_OPERATION  | PROCESS_VM_WRITE | PROCESS_VM_READ,
        FALSE, pid
    );

    if (!hProcess) {
        m_statusLabel->setText(QStringLiteral("无法打开进程 (错误码: %1)").arg(GetLastError()));
        return;
    }

    // 3. 获取 FreeLibrary 地址并创建远程线程卸载 DLL
    HMODULE hKernel32 = GetModuleHandleW(L"kernel32.dll");
    FARPROC pFreeLibrary = GetProcAddress(hKernel32, "FreeLibrary");

    HANDLE hThread = CreateRemoteThread(hProcess, nullptr, 0,
        (LPTHREAD_START_ROUTINE)pFreeLibrary, hTargetModule, 0, nullptr);

    if (!hThread) {
        m_statusLabel->setText(QStringLiteral("创建远程线程失败 (错误码: %1)").arg(GetLastError()));
        CloseHandle(hProcess);
        return;
    }

    // 4. 等待卸载完成
    WaitForSingleObject(hThread, 5000);

    // 5. 检查返回值
    DWORD exitCode = 0;
    GetExitCodeThread(hThread, &exitCode);

    CloseHandle(hThread);
    CloseHandle(hProcess);

    if (exitCode) {
        m_statusLabel->setText(QStringLiteral("卸载成功！已从 %1 (PID: %2) 卸载 DLL")
            .arg(procName).arg(pid));
        QMessageBox::information(this, QStringLiteral("成功"),
            QStringLiteral("已成功从进程 %1 (PID: %2) 卸载 %3")
                .arg(procName).arg(pid).arg(dllFileName));
    } else {
        m_statusLabel->setText(QStringLiteral("卸载失败，FreeLibrary 返回 FALSE"));
        QMessageBox::critical(this, QStringLiteral("失败"),
            QStringLiteral("卸载 DLL 失败，目标进程可能仍在使用该模块。"));
    }

#else
    Q_UNUSED(pid)
    QMessageBox::information(this, QStringLiteral("提示"),
        QStringLiteral("DLL 卸载仅支持 Windows 平台。"));
    m_statusLabel->setText(QStringLiteral("仅 Windows 支持卸载操作"));
#endif
}

// ======================== main ========================
int main(int argc, char *argv[])
{
    QApplication app(argc, argv);

    InjectionWidget w;
    w.show();

    return app.exec();
}
