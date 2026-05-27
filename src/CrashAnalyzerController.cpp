#include "CrashAnalyzerController.h"

#include <algorithm>
#include <QCoreApplication>
#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QFileInfo>
#include <QProcess>
#include <QProcessEnvironment>
#include <QRegularExpression>
#include <QSet>
#include <QStringConverter>
#include <QStandardPaths>
#include <QStringList>
#include <QTemporaryDir>
#include <QTextStream>
#include <QtConcurrent>

namespace {

struct AnalysisRequest {
    QString dmpFile;
    QString packagePath;
    QString symbolsDir;
    QString workspaceRoot;
    QString dumpSymsPath;
    QString stackwalkPath;
    QString reportOutputPath;
};

struct ProcessResult {
    bool success = false;
    int exitCode = -1;
    QString standardOutput;
    QString standardError;
};

struct ReportInspection {
    QSet<QString> referencedModules;
    QHash<QString, QString> warningDebugIds;
};

enum class ReportKind {
    Normal,
    Crash,
    Missing,
    Resolved,
};

struct ReportLine {
    QString text;
    ReportKind kind = ReportKind::Normal;
};

QString reportCategory(ReportKind kind)
{
    switch (kind) {
    case ReportKind::Crash:
        return QStringLiteral("crash");
    case ReportKind::Missing:
        return QStringLiteral("missing");
    case ReportKind::Resolved:
        return QStringLiteral("resolved");
    case ReportKind::Normal:
    default:
        return QStringLiteral("normal");
    }
}

QString findSupportRoot()
{
    const QStringList startingPoints = {
        QCoreApplication::applicationDirPath(),
        QDir::currentPath(),
    };

    for (const QString &start : startingPoints) {
        QDir current(start);
        while (current.exists()) {
            if (QFileInfo::exists(current.filePath(QStringLiteral("dump_syms.exe")))
                || QFileInfo::exists(current.filePath(QStringLiteral("minidump_stackwalk.exe")))
                || QFileInfo::exists(current.filePath(QStringLiteral("external-tools/dump_syms.exe")))
                || QFileInfo::exists(current.filePath(QStringLiteral("external-tools/minidump_stackwalk.exe")))
                || QFileInfo::exists(current.filePath(QStringLiteral("bundle_externals/tools/dump_syms.exe")))
                || QFileInfo::exists(current.filePath(QStringLiteral("bundle_externals/tools/minidump_stackwalk.exe")))
                || QFileInfo::exists(current.filePath(QStringLiteral("Client/bundle_externals/tools/dump_syms.exe")))
                || QFileInfo::exists(current.filePath(QStringLiteral("Client/bundle_externals/tools/minidump_stackwalk.exe")))) {
                return current.absolutePath();
            }
            if (!current.cdUp()) {
                break;
            }
        }
    }

    return QCoreApplication::applicationDirPath();
}

bool isPackagedClientDir(const QString &directoryPath)
{
    const QDir dir(directoryPath);
    return dir.exists(QStringLiteral("platforms"))
        && dir.exists(QStringLiteral("qml"));
}

QString runtimeDataRoot()
{
    const QString appDir = QCoreApplication::applicationDirPath();
    const QDir runtimeDir(appDir);
    if (isPackagedClientDir(appDir)
        || runtimeDir.exists(QStringLiteral("external-tools"))
        || runtimeDir.exists(QStringLiteral("bundle_externals"))
        || runtimeDir.exists(QStringLiteral("bundle_externals/tools"))) {
        return appDir;
    }

    return findSupportRoot();
}

QString locateTool(const QString &supportRoot, const QString &toolName)
{
    const QString appDir = QCoreApplication::applicationDirPath();
    QStringList candidates = {
        QDir(appDir).filePath(toolName),
        QDir(appDir).filePath(QStringLiteral("tools/") + toolName),
        QDir(appDir).filePath(QStringLiteral("external-tools/") + toolName),
        QDir(appDir).filePath(QStringLiteral("bundle_externals/tools/") + toolName),
        QDir(supportRoot).filePath(toolName),
        QDir(supportRoot).filePath(QStringLiteral("tools/") + toolName),
        QDir(supportRoot).filePath(QStringLiteral("external-tools/") + toolName),
        QDir(supportRoot).filePath(QStringLiteral("bundle_externals/tools/") + toolName),
        QDir(supportRoot).filePath(QStringLiteral("Client/") + toolName),
        QDir(supportRoot).filePath(QStringLiteral("Client/tools/") + toolName),
        QDir(supportRoot).filePath(QStringLiteral("Client/bundle_externals/tools/") + toolName),
        QStandardPaths::findExecutable(toolName),
    };
    candidates.removeDuplicates();

    for (const QString &candidate : candidates) {
        if (!candidate.isEmpty() && QFileInfo::exists(candidate)) {
            return QDir::toNativeSeparators(QFileInfo(candidate).absoluteFilePath());
        }
    }

    return {};
}

QString findFirstFile(const QString &directoryPath, const QStringList &filters)
{
    QDirIterator it(directoryPath, filters, QDir::Files, QDirIterator::Subdirectories);
    if (it.hasNext()) {
        return QDir::toNativeSeparators(it.next());
    }
    return {};
}

bool isApkFile(const QString &path)
{
    return QFileInfo(path).suffix().compare(QStringLiteral("apk"), Qt::CaseInsensitive) == 0;
}

bool isSoFile(const QString &path)
{
    return QFileInfo(path).suffix().compare(QStringLiteral("so"), Qt::CaseInsensitive) == 0;
}

QStringList collectSoFiles(const QString &path)
{
    QFileInfo info(path);
    if (!info.exists()) {
        return {};
    }

    if (info.isFile() && isSoFile(path)) {
        return {QDir::toNativeSeparators(info.absoluteFilePath())};
    }

    if (!info.isDir()) {
        return {};
    }

    QStringList results;
    QDirIterator it(info.absoluteFilePath(), {QStringLiteral("*.so")}, QDir::Files, QDirIterator::Subdirectories);
    while (it.hasNext()) {
        results.append(QDir::toNativeSeparators(it.next()));
    }
    results.sort(Qt::CaseInsensitive);
    return results;
}

ProcessResult runProcess(
    const QString &program,
    const QStringList &arguments,
    const QProcessEnvironment &environment = QProcessEnvironment::systemEnvironment())
{
    QProcess process;
    process.setProgram(program);
    process.setArguments(arguments);
    process.setProcessEnvironment(environment);
    process.start();

    if (!process.waitForStarted()) {
        return {};
    }

    process.waitForFinished(-1);

    ProcessResult result;
    result.exitCode = process.exitCode();
    result.standardOutput = QString::fromLocal8Bit(process.readAllStandardOutput());
    result.standardError = QString::fromLocal8Bit(process.readAllStandardError());
    result.success = (process.exitStatus() == QProcess::NormalExit && process.exitCode() == 0);
    return result;
}

bool writeUtf8File(const QString &filePath, const QString &content)
{
    QFile file(filePath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate | QIODevice::Text)) {
        return false;
    }

    QTextStream stream(&file);
    stream.setEncoding(QStringConverter::Utf8);
    stream << content;
    return true;
}

QString extractDisplayName(const QString &line)
{
    static const QRegularExpression rangePattern(
        QStringLiteral("^0x[0-9a-fA-F]+\\s+-\\s+0x[0-9a-fA-F]+\\s+(.*?)\\s+\\?\\?\\?"));
    const QRegularExpressionMatch match = rangePattern.match(line);
    if (match.hasMatch()) {
        return match.captured(1).trimmed();
    }
    return {};
}

QString normalizedModuleName(const QString &name)
{
    QString cleaned = name.trimmed();
    while (cleaned.endsWith(QLatin1Char(']')) || cleaned.endsWith(QLatin1Char(')'))) {
        cleaned.chop(1);
    }
    return cleaned.trimmed();
}

QString describeMissingModule(const QString &name, bool business)
{
    if (business) {
        if (name.startsWith(QStringLiteral("libQt5"), Qt::CaseInsensitive)) {
            return QStringLiteral("Qt module from the APK. Missing symbols break the call chain at framework level.");
        }
        return QStringLiteral("Business-related module. Generate its .sym first, then analyze again.");
    }

    return QStringLiteral("More likely a system or runtime module. Keep it separate from business debugging.");
}

bool isFrameworkLikeModule(const QString &name)
{
    return name.startsWith(QStringLiteral("libQt5"), Qt::CaseInsensitive)
        || name.compare(QStringLiteral("libc++_shared.so"), Qt::CaseInsensitive) == 0;
}

int missingModulePriority(const MissingModuleEntry &entry)
{
    if (entry.category == QStringLiteral("business")) {
        return 0;
    }
    if (entry.name.endsWith(QStringLiteral(".so"), Qt::CaseInsensitive)) {
        return 1;
    }
    if (entry.name.endsWith(QStringLiteral(".oat"), Qt::CaseInsensitive)
        || entry.name.endsWith(QStringLiteral(".apk"), Qt::CaseInsensitive)
        || entry.name.endsWith(QStringLiteral(".jar"), Qt::CaseInsensitive)) {
        return 2;
    }
    return 3;
}

QString summarizeFrame(const QString &line)
{
    const int bangIndex = line.indexOf(QLatin1Char('!'));
    if (bangIndex >= 0) {
        QString frame = line.mid(bangIndex + 1).trimmed();
        const int sourceIndex = frame.indexOf(QStringLiteral(" ["));
        if (sourceIndex > 0) {
            frame = frame.left(sourceIndex).trimmed();
        }
        return frame;
    }
    return line.trimmed();
}

ReportInspection inspectReport(const QString &reportText)
{
    ReportInspection inspection;

    const QStringList splitLines = reportText.split(QLatin1Char('\n'));
    static const QRegularExpression framePattern(QStringLiteral("^\\s*\\d+\\s+([^!\\s]+)"));
    static const QRegularExpression warningPattern(
        QStringLiteral("\\(WARNING: No symbols,\\s*([^,]*),\\s*([^\\)]*)\\)"));

    for (const QString &line : splitLines) {
        const QRegularExpressionMatch frameMatch = framePattern.match(line);
        if (frameMatch.hasMatch()) {
            const QString moduleName = normalizedModuleName(frameMatch.captured(1));
            if (!moduleName.isEmpty()) {
                inspection.referencedModules.insert(moduleName);
            }
        }

        if (!line.contains(QStringLiteral("WARNING: No symbols"))) {
            continue;
        }

        const QRegularExpressionMatch warningMatch = warningPattern.match(line);
        QString moduleName = normalizedModuleName(warningMatch.captured(1));
        if (moduleName.isEmpty()) {
            moduleName = normalizedModuleName(extractDisplayName(line));
        }

        if (moduleName.isEmpty()) {
            continue;
        }

        inspection.referencedModules.insert(moduleName);

        const QString debugId = warningMatch.captured(2).trimmed();
        if (!debugId.isEmpty()) {
            inspection.warningDebugIds.insert(moduleName, debugId);
        }
    }

    return inspection;
}

QSet<QString> preferredBusinessModules(const QSet<QString> &businessModules)
{
    QSet<QString> preferred;
    for (const QString &moduleName : businessModules) {
        if (!isFrameworkLikeModule(moduleName)) {
            preferred.insert(moduleName);
        }
    }

    return preferred.isEmpty() ? businessModules : preferred;
}

QString formatModulePreview(QStringList modules, int limit = 4)
{
    modules.removeAll(QString());
    modules.removeDuplicates();
    std::sort(modules.begin(), modules.end(), [](const QString &left, const QString &right) {
        return left.compare(right, Qt::CaseInsensitive) < 0;
    });

    if (modules.isEmpty()) {
        return {};
    }

    if (modules.size() <= limit) {
        return modules.join(QStringLiteral(", "));
    }

    const QStringList visibleModules = modules.mid(0, limit);
    return QStringLiteral("%1 (+%2 more)")
        .arg(visibleModules.join(QStringLiteral(", ")))
        .arg(modules.size() - limit);
}

QVector<ReportLineEntry> buildReportEntries(const QVector<ReportLine> &lines)
{
    QVector<ReportLineEntry> entries;
    entries.reserve(lines.size());
    for (const ReportLine &line : lines) {
        entries.append({line.text, reportCategory(line.kind)});
    }
    return entries;
}

AnalysisResult parseReportText(
    const QString &reportText,
    const QSet<QString> &businessModules,
    const QString &statusMessage,
    const QString &statusKind)
{
    AnalysisResult result;
    result.success = true;
    result.reportText = reportText;
    result.statusMessage = statusMessage;
    result.statusKind = statusKind;

    QVector<ReportLine> lines;
    QVector<MissingModuleEntry> missingModules;
    QSet<QString> seenModules;

    QString firstResolvedLine;
    QString firstBusinessResolvedLine;
    bool insideCrashedThread = false;

    const QStringList splitLines = reportText.split(QLatin1Char('\n'));
    static const QRegularExpression crashedThreadPattern(QStringLiteral("^Thread\\s+\\d+\\s+\\(crashed\\)$"));
    static const QRegularExpression framePattern(QStringLiteral("^\\s*\\d+\\s+([^!\\s]+)"));
    static const QRegularExpression warningPattern(
        QStringLiteral("\\(WARNING: No symbols,\\s*([^,]*),\\s*([^\\)]*)\\)"));

    for (const QString &rawLine : splitLines) {
        QString line = rawLine;
        ReportKind kind = ReportKind::Normal;
        const QString trimmed = line.trimmed();

        if (line.startsWith(QStringLiteral("Crash reason:"))) {
            result.crashReason = line.section(QLatin1Char(':'), 1).trimmed();
            kind = ReportKind::Crash;
        }

        if (line.startsWith(QStringLiteral("Crash address:"))) {
            kind = ReportKind::Crash;
        }

        if (crashedThreadPattern.match(trimmed).hasMatch()) {
            result.crashedThread = trimmed;
            insideCrashedThread = true;
            kind = ReportKind::Crash;
        } else if (trimmed.startsWith(QStringLiteral("Thread ")) && trimmed.contains(QStringLiteral("(crashed)")) == false) {
            insideCrashedThread = false;
        } else if (trimmed == QStringLiteral("Loaded modules:")) {
            insideCrashedThread = false;
        }

        if (insideCrashedThread && line.contains(QLatin1Char('!'))) {
            kind = ReportKind::Resolved;
            if (firstResolvedLine.isEmpty()) {
                firstResolvedLine = trimmed;
            }

            const QRegularExpressionMatch frameMatch = framePattern.match(line);
            if (frameMatch.hasMatch()) {
                const QString moduleName = normalizedModuleName(frameMatch.captured(1));
                if (businessModules.contains(moduleName)
                    && !moduleName.startsWith(QStringLiteral("libQt5"), Qt::CaseInsensitive)
                    && firstBusinessResolvedLine.isEmpty()) {
                    firstBusinessResolvedLine = trimmed;
                }
            }
        }

        if (insideCrashedThread && kind == ReportKind::Normal && !trimmed.isEmpty()) {
            kind = ReportKind::Crash;
        }

        if (line.contains(QStringLiteral("WARNING: No symbols"))) {
            kind = ReportKind::Missing;

            const QRegularExpressionMatch warningMatch = warningPattern.match(line);
            QString moduleName = normalizedModuleName(warningMatch.captured(1));
            if (moduleName.isEmpty()) {
                moduleName = normalizedModuleName(extractDisplayName(line));
            }

            if (!moduleName.isEmpty() && !seenModules.contains(moduleName)) {
                seenModules.insert(moduleName);
                const bool business = businessModules.contains(moduleName);
                missingModules.append({
                    moduleName,
                    describeMissingModule(moduleName, business),
                    business ? QStringLiteral("business") : QStringLiteral("system"),
                });
            }
        }

        lines.append({line, kind});
    }

    std::sort(missingModules.begin(), missingModules.end(), [](const MissingModuleEntry &left, const MissingModuleEntry &right) {
        const int leftPriority = missingModulePriority(left);
        const int rightPriority = missingModulePriority(right);
        if (leftPriority != rightPriority) {
            return leftPriority < rightPriority;
        }
        return left.name.compare(right.name, Qt::CaseInsensitive) < 0;
    });

    if (result.crashReason.isEmpty()) {
        result.crashReason = QStringLiteral("Not detected");
    }
    if (result.crashedThread.isEmpty()) {
        result.crashedThread = QStringLiteral("Not detected");
    }

    if (!firstBusinessResolvedLine.isEmpty()) {
        result.likelyFrame = summarizeFrame(firstBusinessResolvedLine);
    } else if (!firstResolvedLine.isEmpty()) {
        result.likelyFrame = summarizeFrame(firstResolvedLine);
    } else {
        result.likelyFrame = QStringLiteral("No resolved business frame detected");
    }

    result.missingSummary = QStringLiteral("%1 focus modules").arg(missingModules.size());
    result.missingModules = missingModules;
    result.reportLines = buildReportEntries(lines);
    return result;
}

ProcessResult extractApkLibraries(const QString &apkPath, const QString &outputDir)
{
    QProcessEnvironment env = QProcessEnvironment::systemEnvironment();
    env.insert(QStringLiteral("APK_PATH"), apkPath);
    env.insert(QStringLiteral("OUT_DIR"), outputDir);

    const QString script = QStringLiteral(
        "$ErrorActionPreference='Stop';"
        "Add-Type -AssemblyName System.IO.Compression.FileSystem;"
        "$apk=[System.IO.Compression.ZipFile]::OpenRead($env:APK_PATH);"
        "try {"
        "  foreach ($entry in $apk.Entries) {"
        "    if ($entry.FullName -like 'lib/*/*.so') {"
        "      $target=Join-Path $env:OUT_DIR $entry.FullName;"
        "      $parent=Split-Path -Parent $target;"
        "      if (-not (Test-Path -LiteralPath $parent)) {"
        "        New-Item -ItemType Directory -Path $parent | Out-Null"
        "      }"
        "      [System.IO.Compression.ZipFileExtensions]::ExtractToFile($entry, $target, $true)"
        "    }"
        "  }"
        "} finally {"
        "  $apk.Dispose()"
        "}");

    return runProcess(QStringLiteral("powershell"), {
                          QStringLiteral("-NoProfile"),
                          QStringLiteral("-ExecutionPolicy"),
                          QStringLiteral("Bypass"),
                          QStringLiteral("-Command"),
                          script,
                      },
                      env);
}

AnalysisResult runAnalysis(const AnalysisRequest &request)
{
    if (request.dumpSymsPath.isEmpty()) {
        return {
            false,
            QStringLiteral("dump_syms.exe was not found. Put it in external-tools, next to the app, in the project root, or on PATH."),
        };
    }

    if (request.stackwalkPath.isEmpty()) {
        return {
            false,
            QStringLiteral("minidump_stackwalk.exe was not found. Put it in external-tools, next to the app, in the project root, or on PATH."),
        };
    }

    if (!QFileInfo::exists(request.dmpFile)) {
        return {
            false,
            QStringLiteral("The DMP file does not exist: %1").arg(request.dmpFile),
        };
    }

    QFileInfo packageInfo(request.packagePath);
    if (!packageInfo.exists()) {
        return {
            false,
            QStringLiteral("The APK / SO path does not exist: %1").arg(request.packagePath),
        };
    }

    QDir().mkpath(request.symbolsDir);

    QTemporaryDir temporaryDir(QDir::temp().filePath(QStringLiteral("crash-analyzer-XXXXXX")));
    if (!temporaryDir.isValid()) {
        return {
            false,
            QStringLiteral("Failed to create a temporary working directory."),
        };
    }

    QStringList soFiles;
    if (packageInfo.isFile() && isApkFile(request.packagePath)) {
        const ProcessResult extraction = extractApkLibraries(request.packagePath, temporaryDir.path());
        if (!extraction.success) {
            return {
                false,
                QStringLiteral("APK extraction failed: %1").arg(extraction.standardError.trimmed()),
            };
        }
        soFiles = collectSoFiles(temporaryDir.path());
    } else {
        soFiles = collectSoFiles(request.packagePath);
    }

    if (soFiles.isEmpty()) {
        return {
            false,
            QStringLiteral("No .so files were found for symbol generation."),
        };
    }

    const QString analysisSymbolsDir = QDir(temporaryDir.path()).filePath(QStringLiteral("symbols"));
    QDir().mkpath(analysisSymbolsDir);

    QSet<QString> businessModules;
    QHash<QString, QString> generatedModuleDebugIds;
    int generatedCount = 0;
    QStringList generationWarnings;

    for (const QString &soFile : soFiles) {
        businessModules.insert(QFileInfo(soFile).fileName());

        const ProcessResult dumpResult = runProcess(request.dumpSymsPath, {soFile});
        if (!dumpResult.success || dumpResult.standardOutput.trimmed().isEmpty()) {
            generationWarnings.append(QStringLiteral("%1: %2")
                                          .arg(QFileInfo(soFile).fileName(),
                                               dumpResult.standardError.trimmed().isEmpty()
                                                   ? QStringLiteral("dump_syms produced no output")
                                                   : dumpResult.standardError.trimmed()));
            continue;
        }

        const QStringList symLines = dumpResult.standardOutput.split(QLatin1Char('\n'));
        if (symLines.isEmpty()) {
            generationWarnings.append(QStringLiteral("%1: .sym output is empty").arg(QFileInfo(soFile).fileName()));
            continue;
        }

        static const QRegularExpression modulePattern(
            QStringLiteral("^MODULE\\s+\\S+\\s+\\S+\\s+(\\S+)\\s+(.+)$"));
        const QRegularExpressionMatch moduleMatch = modulePattern.match(symLines.first().trimmed());
        if (!moduleMatch.hasMatch()) {
            generationWarnings.append(QStringLiteral("%1: failed to parse MODULE header").arg(QFileInfo(soFile).fileName()));
            continue;
        }

        const QString debugId = moduleMatch.captured(1).trimmed();
        const QString moduleName = moduleMatch.captured(2).trimmed();
        businessModules.insert(moduleName);

        const QString cacheModuleDir = QDir(request.symbolsDir).filePath(moduleName + QLatin1Char('/') + debugId);
        const QString analysisModuleDir = QDir(analysisSymbolsDir).filePath(moduleName + QLatin1Char('/') + debugId);
        QDir().mkpath(cacheModuleDir);
        QDir().mkpath(analysisModuleDir);

        const QString analysisSymPath = QDir(analysisModuleDir).filePath(moduleName + QStringLiteral(".sym"));
        if (!writeUtf8File(analysisSymPath, dumpResult.standardOutput)) {
            generationWarnings.append(QStringLiteral("%1: failed to stage .sym for this analysis").arg(moduleName));
            continue;
        }

        const QString cacheSymPath = QDir(cacheModuleDir).filePath(moduleName + QStringLiteral(".sym"));
        if (!writeUtf8File(cacheSymPath, dumpResult.standardOutput)) {
            generationWarnings.append(QStringLiteral("%1: failed to cache .sym").arg(moduleName));
        }

        generatedModuleDebugIds.insert(moduleName, debugId);
        ++generatedCount;
    }

    const ProcessResult stackwalkResult = runProcess(request.stackwalkPath, {request.dmpFile, analysisSymbolsDir});
    if (!stackwalkResult.success || stackwalkResult.standardOutput.trimmed().isEmpty()) {
        return {
            false,
            QStringLiteral("minidump_stackwalk failed: %1")
                .arg(stackwalkResult.standardError.trimmed().isEmpty()
                         ? QStringLiteral("it produced no report output")
                         : stackwalkResult.standardError.trimmed()),
        };
    }

    writeUtf8File(request.reportOutputPath, stackwalkResult.standardOutput);

    QString statusMessage = QStringLiteral("Analysis complete. Generated %1 symbol files.").arg(generatedCount);
    QString statusKind = QStringLiteral("success");
    if (!generationWarnings.isEmpty()) {
        statusMessage += QStringLiteral(" %1 modules failed during symbol generation.").arg(generationWarnings.size());
        statusKind = QStringLiteral("warning");
    }

    const ReportInspection inspection = inspectReport(stackwalkResult.standardOutput);
    const QSet<QString> modulesToMatch = preferredBusinessModules(businessModules);

    QStringList matchedBusinessModules;
    for (const QString &moduleName : modulesToMatch) {
        if (inspection.referencedModules.contains(moduleName)) {
            matchedBusinessModules.append(moduleName);
        }
    }

    QStringList debugIdMismatchModules;
    for (auto it = generatedModuleDebugIds.cbegin(); it != generatedModuleDebugIds.cend(); ++it) {
        const QString expectedDebugId = inspection.warningDebugIds.value(it.key());
        if (!expectedDebugId.isEmpty()
            && expectedDebugId.compare(it.value(), Qt::CaseInsensitive) != 0) {
            debugIdMismatchModules.append(it.key());
        }
    }

    if (!debugIdMismatchModules.isEmpty()) {
        statusKind = QStringLiteral("warning");
        statusMessage += QStringLiteral(" Build IDs do not match for %1. Use the exact APK / SO build that produced this DMP.")
            .arg(formatModulePreview(debugIdMismatchModules));
    } else if (!modulesToMatch.isEmpty() && matchedBusinessModules.isEmpty()) {
        statusKind = QStringLiteral("warning");
        statusMessage += QStringLiteral(" The selected APK / SO does not appear to match this DMP. None of its business modules were found in the report.");
    }

    statusMessage += QStringLiteral(" Report saved to %1").arg(QDir::toNativeSeparators(request.reportOutputPath));

    return parseReportText(stackwalkResult.standardOutput, businessModules, statusMessage, statusKind);
}

QVector<ReportLineEntry> placeholderReportEntries()
{
    return {
        {
            QStringLiteral("Select a dmp file and an apk / so input, then start the analysis."),
            QStringLiteral("normal"),
        },
    };
}

} // namespace

CrashAnalyzerController::CrashAnalyzerController(QObject *parent)
    : QObject(parent)
    , m_missingModulesModel(this)
    , m_reportLinesModel(this)
{
    connect(&m_analysisWatcher, &QFutureWatcher<AnalysisResult>::finished, this, &CrashAnalyzerController::handleAnalysisFinished);

    m_crashReason = QStringLiteral("Not analyzed");
    m_crashedThread = QStringLiteral("Not analyzed");
    m_likelyFrame = QStringLiteral("Not analyzed");
    m_missingSummary = QStringLiteral("0 focus modules");
    m_reportLinesModel.setEntries(placeholderReportEntries());
    setStatus(QStringLiteral("Select a dmp file and an apk / so input to begin."), QStringLiteral("info"));
}

QString CrashAnalyzerController::dmpFile() const
{
    return m_dmpFile;
}

void CrashAnalyzerController::setDmpFile(const QString &path)
{
    const QString normalized = QDir::toNativeSeparators(path);
    if (m_dmpFile == normalized) {
        return;
    }
    m_dmpFile = normalized;
    emit dmpFileChanged();
}

QString CrashAnalyzerController::packagePath() const
{
    return m_packagePath;
}

void CrashAnalyzerController::setPackagePath(const QString &path)
{
    const QString normalized = QDir::toNativeSeparators(path);
    if (m_packagePath == normalized) {
        return;
    }
    m_packagePath = normalized;
    emit packagePathChanged();
}

QString CrashAnalyzerController::symbolsDir() const
{
    return m_symbolsDir;
}

void CrashAnalyzerController::setSymbolsDir(const QString &path)
{
    const QString normalized = QDir::toNativeSeparators(path);
    if (m_symbolsDir == normalized) {
        return;
    }
    m_symbolsDir = normalized;
    emit symbolsDirChanged();
}

QString CrashAnalyzerController::reportText() const
{
    return m_reportText;
}

QString CrashAnalyzerController::crashReason() const
{
    return m_crashReason;
}

QString CrashAnalyzerController::crashedThread() const
{
    return m_crashedThread;
}

QString CrashAnalyzerController::likelyFrame() const
{
    return m_likelyFrame;
}

QString CrashAnalyzerController::missingSummary() const
{
    return m_missingSummary;
}

QString CrashAnalyzerController::statusMessage() const
{
    return m_statusMessage;
}

QString CrashAnalyzerController::statusKind() const
{
    return m_statusKind;
}

QString CrashAnalyzerController::reportFilter() const
{
    return m_reportFilter;
}

void CrashAnalyzerController::setReportFilter(const QString &filter)
{
    const QString normalized = filter.isEmpty() ? QStringLiteral("all") : filter;
    if (m_reportFilter == normalized) {
        return;
    }
    m_reportFilter = normalized;
    m_reportLinesModel.setFilter(normalized);
    emit reportFilterChanged();
    emit reportChanged();
}

bool CrashAnalyzerController::analyzing() const
{
    return m_analyzing;
}

bool CrashAnalyzerController::hasReport() const
{
    return !m_reportText.trimmed().isEmpty();
}

MissingModuleModel *CrashAnalyzerController::missingModulesModel()
{
    return &m_missingModulesModel;
}

ReportLineModel *CrashAnalyzerController::reportLinesModel()
{
    return &m_reportLinesModel;
}

void CrashAnalyzerController::analyze()
{
    if (m_analyzing) {
        return;
    }

    if (m_dmpFile.trimmed().isEmpty() && m_packagePath.trimmed().isEmpty()) {
        setStatus(QStringLiteral("Select both a dmp file and an apk / so input before starting analysis."), QStringLiteral("error"));
        return;
    }
    if (m_dmpFile.trimmed().isEmpty()) {
        setStatus(QStringLiteral("Select a dmp file before starting analysis."), QStringLiteral("error"));
        return;
    }
    if (m_packagePath.trimmed().isEmpty()) {
        setStatus(QStringLiteral("Select an apk, a so file, or a so folder before starting analysis."), QStringLiteral("error"));
        return;
    }

    const QString dataRoot = runtimeDataRoot();
    const QString supportRoot = findSupportRoot();
    AnalysisRequest request;
    request.dmpFile = m_dmpFile;
    request.packagePath = m_packagePath;
    request.symbolsDir = m_symbolsDir.trimmed().isEmpty()
        ? QDir::toNativeSeparators(QDir(dataRoot).filePath(QStringLiteral("symbols")))
        : m_symbolsDir;
    request.workspaceRoot = supportRoot;
    request.dumpSymsPath = locateTool(supportRoot, QStringLiteral("dump_syms.exe"));
    request.stackwalkPath = locateTool(supportRoot, QStringLiteral("minidump_stackwalk.exe"));
    request.reportOutputPath = QDir(dataRoot).filePath(QStringLiteral("report.txt"));

    m_analyzing = true;
    emit analyzingChanged();
    setStatus(QStringLiteral("Analyzing. Please wait..."), QStringLiteral("info"));

    m_analysisWatcher.setFuture(QtConcurrent::run([request]() {
        return runAnalysis(request);
    }));
}

bool CrashAnalyzerController::exportReport(const QString &filePath)
{
    if (!hasReport()) {
        setStatus(QStringLiteral("There is no report to export."), QStringLiteral("error"));
        return false;
    }

    if (filePath.trimmed().isEmpty()) {
        setStatus(QStringLiteral("The export path is empty."), QStringLiteral("error"));
        return false;
    }

    if (!writeUtf8File(filePath, m_reportText)) {
        setStatus(
            QStringLiteral("Export failed: cannot write %1").arg(QDir::toNativeSeparators(filePath)),
            QStringLiteral("error"));
        return false;
    }

    setStatus(QStringLiteral("Report exported to %1").arg(QDir::toNativeSeparators(filePath)), QStringLiteral("success"));
    return true;
}

void CrashAnalyzerController::handleAnalysisFinished()
{
    const AnalysisResult result = m_analysisWatcher.result();
    m_analyzing = false;
    emit analyzingChanged();

    if (!result.success) {
        setStatus(
            result.errorMessage.isEmpty() ? QStringLiteral("Analysis failed.") : result.errorMessage,
            QStringLiteral("error"));
        return;
    }

    applyResult(result);
}

void CrashAnalyzerController::loadExistingReportPreview()
{
    const QString reportPath = QDir(runtimeDataRoot()).filePath(QStringLiteral("report.txt"));
    QFile reportFile(reportPath);
    if (!reportFile.open(QIODevice::ReadOnly | QIODevice::Text)) {
        return;
    }

    const QString previewText = QString::fromUtf8(reportFile.readAll());
    if (previewText.trimmed().isEmpty()) {
        return;
    }

    QSet<QString> businessModules;
    if (!m_packagePath.trimmed().isEmpty()) {
        for (const QString &soFile : collectSoFiles(QFileInfo(m_packagePath).absolutePath())) {
            businessModules.insert(QFileInfo(soFile).fileName());
        }
    }

    AnalysisResult preview = parseReportText(
        previewText,
        businessModules,
        QStringLiteral("Loaded the existing report.txt preview."),
        QStringLiteral("info"));
    applyResult(preview);
}

void CrashAnalyzerController::applyResult(const AnalysisResult &result)
{
    m_reportText = result.reportText;
    m_crashReason = result.crashReason;
    m_crashedThread = result.crashedThread;
    m_likelyFrame = result.likelyFrame;
    m_missingSummary = result.missingSummary;
    m_missingModulesModel.setModules(result.missingModules);
    m_reportLinesModel.setEntries(result.reportLines);
    m_reportLinesModel.setFilter(m_reportFilter);
    setStatus(result.statusMessage, result.statusKind);

    emit reportChanged();
    emit summaryChanged();
}

void CrashAnalyzerController::setStatus(const QString &message, const QString &kind)
{
    const QString normalizedKind = kind.isEmpty() ? QStringLiteral("info") : kind;
    if (m_statusMessage == message && m_statusKind == normalizedKind) {
        return;
    }

    m_statusMessage = message;
    m_statusKind = normalizedKind;
    emit statusChanged();
}
