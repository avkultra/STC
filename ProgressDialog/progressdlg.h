#ifndef PROGRESSDLG_H
#define PROGRESSDLG_H

#include <QDialog>
#include <QLabel>
#include <QProgressBar>
#include <QPushButton>
#include <QVBoxLayout>
#include <QTextEdit>
#include <QCloseEvent>

class CProgressDlg : public QDialog
{
    Q_OBJECT

public:
    explicit CProgressDlg(QWidget* parent = nullptr);

    void setMaximum(int max);
    void updateProgress(int success, int errors, const QStringList& errorFiles);
    void complete(int totalRecords = 0, int totalErrors = 0);

signals:
    void cancelled();

protected:
    void closeEvent(QCloseEvent* event) override;

private:
    QProgressBar* m_progressBar;
    QLabel* m_statusLabel;
    QLabel* m_successLabel;
    QLabel* m_errorLabel;
    QTextEdit* m_errorText;
    QPushButton* m_cancelButton;

    int m_totalFiles;
    int m_processedFiles;
    int m_successCount;
    int m_errorCount;
    QStringList m_errorFiles;
};

#endif // PROGRESSDLG_H
