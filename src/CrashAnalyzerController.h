#pragma once

#include <QFutureWatcher>
#include <QHash>
#include <QObject>
#include <QString>

#include "MissingModuleModel.h"
#include "ReportLineModel.h"

struct AnalysisResult {
    bool success = false;
    QString errorMessage;
    QString reportText;
    QString crashReason;
    QString crashedThread;
    QString likelyFrame;
    QString missingSummary;
    QString statusMessage;
    QString statusKind = QStringLiteral("info");
    QVector<ReportLineEntry> reportLines;
    QVector<MissingModuleEntry> missingModules;
};

class CrashAnalyzerController final : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString dmpFile READ dmpFile WRITE setDmpFile NOTIFY dmpFileChanged)
    Q_PROPERTY(QString packagePath READ packagePath WRITE setPackagePath NOTIFY packagePathChanged)
    Q_PROPERTY(QString symbolsDir READ symbolsDir WRITE setSymbolsDir NOTIFY symbolsDirChanged)
    Q_PROPERTY(QString reportText READ reportText NOTIFY reportChanged)
    Q_PROPERTY(QString crashReason READ crashReason NOTIFY summaryChanged)
    Q_PROPERTY(QString crashedThread READ crashedThread NOTIFY summaryChanged)
    Q_PROPERTY(QString likelyFrame READ likelyFrame NOTIFY summaryChanged)
    Q_PROPERTY(QString missingSummary READ missingSummary NOTIFY summaryChanged)
    Q_PROPERTY(QString statusMessage READ statusMessage NOTIFY statusChanged)
    Q_PROPERTY(QString statusKind READ statusKind NOTIFY statusChanged)
    Q_PROPERTY(QString reportFilter READ reportFilter WRITE setReportFilter NOTIFY reportFilterChanged)
    Q_PROPERTY(bool analyzing READ analyzing NOTIFY analyzingChanged)
    Q_PROPERTY(bool hasReport READ hasReport NOTIFY reportChanged)
    Q_PROPERTY(MissingModuleModel *missingModulesModel READ missingModulesModel CONSTANT)
    Q_PROPERTY(ReportLineModel *reportLinesModel READ reportLinesModel CONSTANT)

public:
    explicit CrashAnalyzerController(QObject *parent = nullptr);
    ~CrashAnalyzerController() override = default;

    QString dmpFile() const;
    void setDmpFile(const QString &path);

    QString packagePath() const;
    void setPackagePath(const QString &path);

    QString symbolsDir() const;
    void setSymbolsDir(const QString &path);

    QString reportText() const;

    QString crashReason() const;
    QString crashedThread() const;
    QString likelyFrame() const;
    QString missingSummary() const;

    QString statusMessage() const;
    QString statusKind() const;
    QString reportFilter() const;
    void setReportFilter(const QString &filter);

    bool analyzing() const;
    bool hasReport() const;

    MissingModuleModel *missingModulesModel();
    ReportLineModel *reportLinesModel();

    Q_INVOKABLE void analyze();
    Q_INVOKABLE bool exportReport(const QString &filePath);

signals:
    void dmpFileChanged();
    void packagePathChanged();
    void symbolsDirChanged();
    void reportChanged();
    void summaryChanged();
    void statusChanged();
    void reportFilterChanged();
    void analyzingChanged();

private slots:
    void handleAnalysisFinished();

private:
    void loadExistingReportPreview();
    void applyResult(const AnalysisResult &result);
    void setStatus(const QString &message, const QString &kind);

    QString m_dmpFile;
    QString m_packagePath;
    QString m_symbolsDir;
    QString m_reportText;
    QString m_crashReason;
    QString m_crashedThread;
    QString m_likelyFrame;
    QString m_missingSummary;
    QString m_statusMessage;
    QString m_statusKind = QStringLiteral("info");
    QString m_reportFilter = QStringLiteral("all");
    bool m_analyzing = false;
    MissingModuleModel m_missingModulesModel;
    ReportLineModel m_reportLinesModel;
    QFutureWatcher<AnalysisResult> m_analysisWatcher;
};
