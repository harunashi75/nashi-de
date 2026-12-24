#include "aurbackend.h"

#include "pacmanbackend.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QProcess>
#include <QRegularExpression>
#include <QStandardPaths>
#include <QUrlQuery>

#include <memory>
#include <utility>

using namespace Qt::StringLiterals;

namespace
{
const QString aur = u"https://aur.archlinux.org"_s;
// Ce qui reste de la sortie d'un programme, pour dire pourquoi il a échoué
constexpr qsizetype keptOutput = 64 * 1024;
}

AurBackend::AurBackend(PacmanBackend *pacman, QObject *parent)
    : QObject(parent)
    , m_pacman(pacman)
    , m_pacmanProgram(QStandardPaths::findExecutable(u"pacman"_s))
    , m_makepkg(QStandardPaths::findExecutable(u"makepkg"_s))
    , m_tar(QStandardPaths::findExecutable(u"tar"_s))
    , m_folder(QDir::homePath() + u"/.cache/nashi-store/aur"_s)
    , m_book(QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation) + u"/Nashi/nashi-store/recipes"_s)
{
    m_fetch = [this](const QUrl &url, std::function<void(bool, const QByteArray &)> done) {
        defaultFetch(url, std::move(done));
    };
    if (m_pacman) {
        connect(m_pacman, &PacmanBackend::finished, this, [this](int operation, bool ok, const QString &error) {
            if (!m_running || operation != m_pacmanOperation)
                return;
            m_pacmanOperation = 0;
            const auto next = std::exchange(m_afterPacman, {});
            if (next)
                next(ok, error);
        });
    }
}

bool AurBackend::available() const
{
    return !m_makepkg.isEmpty() && !m_tar.isEmpty() && !m_pacmanProgram.isEmpty() && m_pacman && m_pacman->canChange();
}

void AurBackend::setPrograms(const QString &pacman, const QString &makepkg, const QString &tar)
{
    m_pacmanProgram = pacman;
    m_makepkg = makepkg;
    m_tar = tar;
}

QUrl AurBackend::infoUrl(const QStringList &names)
{
    QUrl url(aur + u"/rpc/v5/info"_s);
    QUrlQuery query;
    for (const QString &name : names)
        query.addQueryItem(u"arg[]"_s, name);
    url.setQuery(query);
    return url;
}

QUrl AurBackend::searchUrl(const QString &text)
{
    QUrl url(aur);
    url.setPath(u"/rpc/v5/search/"_s + text, QUrl::DecodedMode);
    url.setQuery(u"by=name-desc"_s);
    return url;
}

QUrl AurBackend::recipeUrl(const QString &base)
{
    QUrl url(aur + u"/cgit/aur.git/plain/PKGBUILD"_s);
    url.setQuery(QUrlQuery{{u"h"_s, base}});
    return url;
}

QUrl AurBackend::snapshotUrl(const QString &base)
{
    return QUrl(aur + u"/cgit/aur.git/snapshot/"_s + base + u".tar.gz"_s);
}

void AurBackend::defaultFetch(const QUrl &url, std::function<void(bool, const QByteArray &)> done)
{
    if (!m_network) {
        m_network = new QNetworkAccessManager(this);
        m_network->setTransferTimeout(30000);
    }
    QNetworkRequest request(url);
    request.setHeader(QNetworkRequest::UserAgentHeader, u"nashi-store"_s);
    // Le serveur de l'AUR ferme ses connexions HTTP/2 (GOAWAY) en pleine
    // requête, et Qt la fait alors échouer : HTTP/1.1
    request.setAttribute(QNetworkRequest::Http2AllowedAttribute, false);
    QNetworkReply *reply = m_network->get(request);
    connect(reply, &QNetworkReply::finished, this, [reply, done = std::move(done)] {
        reply->deleteLater();
        const int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        done(reply->error() == QNetworkReply::NoError && status == 200, reply->readAll());
    });
}

void AurBackend::search(const QString &text)
{
    const QString wanted = text.trimmed().toLower();
    // L'API refuse moins de deux lettres
    if (wanted.size() < 2) {
        emit searched(text, {}, {});
        return;
    }
    m_fetch(searchUrl(wanted), [this, text](bool ok, const QByteArray &data) {
        if (!ok) {
            emit searched(text, {}, tr("L’AUR ne répond pas."));
            return;
        }
        QString error;
        const auto packages = StoreLogic::aurPackages(data, &error);
        emit searched(text, packages, error);
    });
}

void AurBackend::describe(const QStringList &names)
{
    for (qsizetype i = 0; i < names.size(); i += infoBatch) {
        const QStringList batch = names.mid(i, infoBatch);
        m_fetch(infoUrl(batch), [this, batch](bool ok, const QByteArray &data) {
            QString error;
            const auto packages = ok ? StoreLogic::aurPackages(data, &error) : QList<StoreLogic::AurPackage>();
            if (!ok || !error.isEmpty())
                emit describeFailed(batch);
            else
                emit described(packages);
        });
    }
}

void AurBackend::readRecipe(const QString &base)
{
    if (!StoreLogic::validPackageName(base)) {
        emit recipeRead(base, {}, false);
        return;
    }
    m_fetch(recipeUrl(base), [this, base](bool ok, const QByteArray &data) {
        emit recipeRead(base, ok ? QString::fromUtf8(data) : QString(), ok);
    });
}

int AurBackend::run(const QString &verb, const QString &package)
{
    Job job;
    job.operation = ++m_next;
    job.verb = verb;
    job.target = package;
    m_queue.append(job);
    if (!m_running)
        startNext();
    return job.operation;
}

void AurBackend::cancel(int operation)
{
    for (qsizetype i = 0; i < m_queue.size(); ++i) {
        if (m_queue.at(i).operation == operation) {
            m_queue.removeAt(i);
            emit finished(operation, false, tr("Arrêté."));
            return;
        }
    }
    if (!m_running || m_job.operation != operation)
        return;
    // Ce qui tourne en utilisateur s'arrête ; pacman en root finit d'abord
    m_job.cancelled = true;
    if (m_process)
        m_process->terminate();
}

void AurBackend::startNext()
{
    if (m_running || m_queue.isEmpty())
        return;
    m_job = m_queue.takeFirst();
    m_running = true;
    if (!StoreLogic::validPackageName(m_job.target)) {
        finish(false, tr("Nom de paquet refusé : %1").arg(m_job.target));
        return;
    }
    if (!available()) {
        finish(false, tr("Il faut makepkg et pkexec pour installer depuis l’AUR."));
        return;
    }
    emit progress(m_job.operation, -1);
    m_job.seen.insert(u"base-devel"_s);
    resolve({m_job.target});
}

void AurBackend::resolve(const QStringList &names)
{
    const int operation = m_job.operation;
    m_fetch(infoUrl(names), [this, operation, names](bool ok, const QByteArray &data) {
        if (!m_running || m_job.operation != operation)
            return;
        if (m_job.cancelled)
            return finish(false, tr("Arrêté."));
        if (!ok)
            return finish(false, tr("L’AUR ne répond pas."));

        for (const StoreLogic::AurPackage &package : StoreLogic::aurPackages(data)) {
            if (!m_job.aur.contains(package.name)) {
                m_job.aur.insert(package.name, package);
                m_job.unexpanded.append(package.name);
            }
        }
        if (!m_job.aur.contains(m_job.target))
            return finish(false, tr("« %1 » n’est pas dans l’AUR.").arg(m_job.target));

        // Ce que l'AUR n'a pas sous ce nom : un paquet qui le fournit
        QStringList missing;
        for (const QString &name : names) {
            if (!m_job.aur.contains(name))
                missing.append(name);
        }
        provide(missing, {});
    });
}

void AurBackend::provide(QStringList missing, QStringList found)
{
    if (missing.isEmpty()) {
        if (found.isEmpty())
            return expand();
        return resolve(found);
    }
    const int operation = m_job.operation;
    const QString name = missing.takeFirst();
    QUrl url = searchUrl(name);
    url.setQuery(u"by=provides"_s);
    m_fetch(url, [this, operation, name, missing, found](bool ok, const QByteArray &data) mutable {
        if (!m_running || m_job.operation != operation)
            return;
        const auto candidates = ok ? StoreLogic::aurPackages(data) : QList<StoreLogic::AurPackage>();
        if (candidates.isEmpty())
            return finish(false, tr("Une dépendance est introuvable : %1.").arg(name));
        // Le plus populaire de ceux qui le fournissent
        auto best = candidates.first();
        for (const auto &package : candidates) {
            if (package.popularity > best.popularity)
                best = package;
        }
        // La recherche ne donne pas les dépendances : resolve() redemande
        m_job.providers.insert(name, best.name);
        if (!m_job.aur.contains(best.name) && !found.contains(best.name))
            found.append(best.name);
        provide(missing, found);
    });
}

QHash<QString, QString> AurBackend::providers() const
{
    QHash<QString, QString> result = m_job.providers;
    for (const auto &package : std::as_const(m_job.aur)) {
        result.insert(package.name, package.name);
        for (const QString &p : package.provides)
            result.insert(StoreLogic::dependencyName(p), package.name);
    }
    return result;
}

void AurBackend::expand()
{
    // Ce que demandent les nouveaux paquets, et que personne ici ne fournit
    const QHash<QString, QString> provided = providers();
    QStringList dependencies;
    const QStringList names = std::exchange(m_job.unexpanded, {});
    for (const QString &name : names) {
        const auto &package = m_job.aur[name];
        for (const QString &dependency : package.depends + package.makeDepends) {
            const QString bare = StoreLogic::dependencyName(dependency);
            if (bare.isEmpty() || provided.contains(bare) || m_job.seen.contains(bare))
                continue;
            m_job.seen.insert(bare);
            dependencies.append(dependency);
        }
    }
    // base-devel sert à toute construction
    if (names.contains(m_job.target))
        dependencies.append(u"base-devel"_s);
    if (dependencies.isEmpty())
        plan();
    else
        classify(dependencies);
}

void AurBackend::classify(const QStringList &dependencies)
{
    const int operation = m_job.operation;
    // Ce qui n'est pas déjà satisfait
    runProcess(m_pacmanProgram, QStringList{u"-T"_s, u"--"_s} + dependencies, {},
        [this, operation](int code, const QString &output) {
            if (!m_running || m_job.operation != operation)
                return;
            if (code != 0 && code != 127)
                return finish(false, tr("pacman ne peut pas vérifier les dépendances."));
            QStringList unsatisfied;
            for (const QString &line : output.split(u'\n')) {
                const QString bare = StoreLogic::dependencyName(line);
                if (!bare.isEmpty() && StoreLogic::validPackageName(bare) && !unsatisfied.contains(bare))
                    unsatisfied.append(bare);
            }
            if (unsatisfied.isEmpty())
                return plan();
            // Dans les dépôts, ou sinon dans l'AUR
            runProcess(m_pacmanProgram, QStringList{u"-Sp"_s, u"--noconfirm"_s, u"--print-format"_s, u"%n"_s, u"--"_s} + unsatisfied, {},
                [this, operation, unsatisfied](int, const QString &missing) {
                    if (!m_running || m_job.operation != operation)
                        return;
                    static const QRegularExpression notFound(u"target not found: (\\S+)"_s);
                    QStringList fromAur;
                    auto it = notFound.globalMatch(missing);
                    while (it.hasNext())
                        fromAur.append(it.next().captured(1));
                    for (const QString &name : unsatisfied) {
                        if (!fromAur.contains(name) && !m_job.repo.contains(name))
                            m_job.repo.append(name);
                    }
                    if (fromAur.isEmpty())
                        plan();
                    else
                        resolve(fromAur);
                });
        });
}

void AurBackend::plan()
{
    // Les dépendances avant ceux qui en ont besoin
    const QHash<QString, QString> providers = this->providers();
    QStringList names;
    QSet<QString> visiting;
    std::function<void(const QString &)> visit = [&](const QString &name) {
        if (names.contains(name) || visiting.contains(name))
            return;
        visiting.insert(name);
        const auto &package = m_job.aur[name];
        for (const QString &dependency : package.depends + package.makeDepends) {
            const QString provider = providers.value(StoreLogic::dependencyName(dependency));
            if (!provider.isEmpty() && provider != name)
                visit(provider);
        }
        names.append(name);
    };
    visit(m_job.target);
    m_job.order.clear();
    for (const QString &name : std::as_const(names)) {
        const QString base = m_job.aur[name].base;
        if (!m_job.order.contains(base))
            m_job.order.append(base);
    }
    m_job.steps = int(m_job.order.size()) * 2 + (m_job.repo.isEmpty() ? 0 : 1);
    m_job.step = 0;
    emit progress(m_job.operation, 0);
    download(0);
}

bool AurBackend::review()
{
    // Installer : l'avertissement et la recette du logiciel demandé ont été
    // montrés avant, pas celles de ce qu'il fait venir de l'AUR
    const bool installing = m_job.verb != "update"_L1;
    const QString asked = installing ? m_job.aur.value(m_job.target).base : QString();
    QList<RecipeChange> changes;
    for (const QString &base : std::as_const(m_job.order)) {
        if (base == asked)
            continue;
        const Recipe recipe = m_job.recipes.value(base);
        const Recipe known = m_book.load(base);
        const QByteArray fingerprint = recipe.fingerprint();
        if (fingerprint != known.fingerprint() && fingerprint != m_approved.value(base))
            changes.append(RecipeChange::between(base, known, recipe));
    }
    if (changes.isEmpty())
        return true;
    emit recipeChanged(m_job.operation, changes);
    finish(false, installing
        ? tr("%1 installe aussi d’autres logiciels de l’AUR : leurs recettes sont à lire, ouvre le Store.").arg(m_job.target)
        : tr("La recette de %1 est à lire avant de le mettre à jour : ouvre le Store.").arg(m_job.target));
    return false;
}

void AurBackend::installRepo()
{
    const int operation = m_job.operation;
    m_afterPacman = [this, operation](bool ok, const QString &error) {
        if (!m_running || m_job.operation != operation)
            return;
        if (!ok)
            return finish(false, error);
        if (m_job.cancelled)
            return finish(false, tr("Arrêté."));
        advance();
        build(0);
    };
    m_pacmanOperation = m_pacman->run(u"deps"_s, m_job.repo);
}

void AurBackend::download(int index)
{
    if (index >= m_job.order.size()) {
        if (!review())
            return;
        if (m_job.repo.isEmpty())
            build(0);
        else
            installRepo();
        return;
    }
    const QString base = m_job.order.at(index);
    const int operation = m_job.operation;
    // Le nom devient un dossier
    if (!StoreLogic::validPackageName(base))
        return finish(false, tr("Nom de paquet refusé : %1").arg(base));
    QDir(m_folder + u'/' + base).removeRecursively();
    QDir().mkpath(m_folder);
    m_fetch(snapshotUrl(base), [this, operation, index, base](bool ok, const QByteArray &data) {
        if (!m_running || m_job.operation != operation)
            return;
        if (m_job.cancelled)
            return finish(false, tr("Arrêté."));
        const QString archive = m_folder + u'/' + base + u".tar.gz"_s;
        QFile file(archive);
        if (!ok || !file.open(QIODevice::WriteOnly) || file.write(data) != data.size()) {
            return finish(false, tr("Impossible de télécharger la recette de %1.").arg(base));
        }
        file.close();
        runProcess(m_tar, {u"-xzf"_s, archive, u"-C"_s, m_folder}, m_folder,
            [this, operation, index, base, archive](int code, const QString &) {
                if (!m_running || m_job.operation != operation)
                    return;
                QFile::remove(archive);
                if (m_job.cancelled)
                    return finish(false, tr("Arrêté."));
                const Recipe recipe = code == 0 ? Recipe::read(m_folder + u'/' + base) : Recipe();
                if (!recipe.files.contains(u"PKGBUILD"_s))
                    return finish(false, tr("La recette de %1 est illisible.").arg(base));
                m_job.recipes.insert(base, recipe);
                download(index + 1);
            });
    });
}

void AurBackend::build(int index)
{
    // Construite et installée : c'est à elle que la prochaine se comparera
    if (index > 0) {
        const QString base = m_job.order.at(index - 1);
        if (!m_book.save(base, m_job.recipes.value(base)))
            qWarning().noquote() << "Store : la recette de" << base << "n'a pas pu être gardée";
        m_approved.remove(base);
    }
    if (index >= m_job.order.size())
        return finish(true, {});
    make(index);
}

void AurBackend::make(int index)
{
    const QString base = m_job.order.at(index);
    const QString folder = m_folder + u'/' + base;
    const int operation = m_job.operation;
    runProcess(m_makepkg,
        {u"--force"_s, u"--cleanbuild"_s, u"--noconfirm"_s, u"--nocheck"_s, u"--noprogressbar"_s}, folder,
        [this, operation, index, folder](int code, const QString &output) {
            if (!m_running || m_job.operation != operation)
                return;
            if (m_job.cancelled)
                return finish(false, tr("Arrêté."));
            if (code != 0)
                return finish(false, StoreLogic::makepkgFailure(code, output));
            advance();
            runProcess(m_makepkg, {u"--packagelist"_s}, folder,
                [this, operation, index](int, const QString &list) {
                    if (!m_running || m_job.operation != operation)
                        return;
                    QStringList files;
                    for (const QString &line : list.split(u'\n')) {
                        const QString path = line.trimmed();
                        const QString name = StoreLogic::packageOfFile(path);
                        if (m_job.aur.contains(name) && QFileInfo::exists(path))
                            files.append(path);
                    }
                    if (files.isEmpty())
                        return finish(false, tr("makepkg n’a rien construit."));
                    installBuilt(index, files);
                });
        });
}

void AurBackend::installBuilt(int index, const QStringList &files)
{
    QStringList target;
    QStringList dependencies;
    for (const QString &file : files)
        (StoreLogic::packageOfFile(file) == m_job.target ? target : dependencies).append(file);

    const int operation = m_job.operation;
    // Les dépendances d'abord, puis ce qui a été demandé
    const auto installTarget = [this, operation, index, target] {
        if (target.isEmpty()) {
            advance();
            return build(index + 1);
        }
        m_afterPacman = [this, operation, index](bool ok, const QString &error) {
            if (!m_running || m_job.operation != operation)
                return;
            if (!ok)
                return finish(false, error);
            advance();
            if (m_job.cancelled && index + 1 < m_job.order.size())
                return finish(false, tr("Arrêté."));
            build(index + 1);
        };
        m_pacmanOperation = m_pacman->run(u"local"_s, target);
    };
    if (dependencies.isEmpty())
        return installTarget();
    m_afterPacman = [this, operation, installTarget](bool ok, const QString &error) {
        if (!m_running || m_job.operation != operation)
            return;
        if (!ok)
            return finish(false, error);
        installTarget();
    };
    m_pacmanOperation = m_pacman->run(u"local-deps"_s, dependencies);
}

void AurBackend::advance()
{
    m_job.step = std::min(m_job.step + 1, m_job.steps);
    emit progress(m_job.operation, m_job.steps > 0 ? double(m_job.step) / m_job.steps : -1);
}

void AurBackend::finish(bool ok, const QString &error)
{
    const int operation = m_job.operation;
    m_running = false;
    m_afterPacman = {};
    m_pacmanOperation = 0;
    m_job = {};
    emit finished(operation, ok, error);
    startNext();
}

void AurBackend::runProcess(const QString &program, const QStringList &args, const QString &folder,
                            std::function<void(int, const QString &)> done)
{
    auto *process = new QProcess(this);
    auto env = QProcessEnvironment::systemEnvironment();
    env.insert(u"LC_ALL"_s, u"C"_s);
    if (!folder.isEmpty()) {
        process->setWorkingDirectory(folder);
        // Les paquets construits restent à côté de leur recette : c'est là
        // que l'assistant root accepte de les prendre
        env.insert(u"PKGDEST"_s, folder);
    }
    process->setProcessEnvironment(env);
    process->setProcessChannelMode(QProcess::MergedChannels);
    auto output = std::make_shared<QByteArray>();
    connect(process, &QProcess::readyRead, process, [process, output] {
        output->append(process->readAll());
        if (output->size() > keptOutput)
            output->remove(0, output->size() - keptOutput);
    });
    auto finished = std::make_shared<bool>(false);
    const auto end = [this, process, output, finished, done](int code) {
        if (*finished)
            return;
        *finished = true;
        output->append(process->readAll());
        if (m_process == process)
            m_process = nullptr;
        process->deleteLater();
        done(code, QString::fromUtf8(*output));
    };
    connect(process, &QProcess::finished, this, [end](int code, QProcess::ExitStatus status) {
        end(status == QProcess::NormalExit ? code : 1);
    });
    connect(process, &QProcess::errorOccurred, this, [end](QProcess::ProcessError error) {
        if (error == QProcess::FailedToStart)
            end(127);
    });
    m_process = process;
    process->start(program, args);
}
