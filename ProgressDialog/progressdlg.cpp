#include "progressdlg.h"
#include <QTimer>

CProgressDlg::CProgressDlg(QWidget* parent)
    : QDialog(parent)
    , m_totalFiles(0)
    , m_processedFiles(0)
    , m_successCount(0)
    , m_errorCount(0)
{
    setWindowTitle("Импорт файлов");
    setMinimumSize(400, 300);

    QVBoxLayout* layout = new QVBoxLayout(this);

    m_statusLabel = new QLabel("Подготовка к импорту...", this);
    layout->addWidget(m_statusLabel);

    m_progressBar = new QProgressBar(this);
    m_progressBar->setTextVisible(true);
    layout->addWidget(m_progressBar);

    m_successLabel = new QLabel("Успешно: 0", this);
    layout->addWidget(m_successLabel);

    m_errorLabel = new QLabel("Ошибок: 0", this);
    layout->addWidget(m_errorLabel);

    m_errorText = new QTextEdit(this);
    m_errorText->setReadOnly(true);
    m_errorText->setMaximumHeight(100);
    layout->addWidget(new QLabel("Файлы с ошибками:", this));
    layout->addWidget(m_errorText);

    m_cancelButton = new QPushButton("Отмена", this);
    connect(m_cancelButton, &QPushButton::clicked, this, [this]()
    {
        emit cancelled();
        reject();
    });
    layout->addWidget(m_cancelButton);
}

void CProgressDlg::setMaximum(int max)
{
    m_totalFiles = max;
    m_progressBar->setMaximum(max);
}

void CProgressDlg::updateProgress(int success, int errors, const QStringList& errorFiles)
{
    m_successCount = success;
    m_errorCount = errors;
    m_errorFiles = errorFiles;
    m_processedFiles = success + errors;

    m_progressBar->setValue(m_processedFiles);
    m_statusLabel->setText(QString("Обработано: %1 из %2").arg(m_processedFiles).arg(m_totalFiles));
    m_successLabel->setText(QString("Успешно: %1").arg(success));
    m_errorLabel->setText(QString("Ошибок: %1").arg(errors));

    m_errorText->clear();
    for (const QString &file : errorFiles)
    {
        m_errorText->append(file);
    }
}

void CProgressDlg::complete(int totalRecords, int totalErrors)
{
    m_progressBar->setValue(m_totalFiles);
    m_cancelButton->setEnabled(false);
    m_statusLabel->setText("Импорт завершен!");
    m_successLabel->setText(QString("Успешно: %1 записей").arg(totalRecords));
    m_errorLabel->setText(QString("Ошибок: %1").arg(totalErrors));

    QTimer::singleShot(2000, this, &QDialog::accept);
}

void CProgressDlg::closeEvent(QCloseEvent* event)
{
    if (m_progressBar->value() < m_progressBar->maximum())
    {
        emit cancelled();
    }
    event->accept();
}
