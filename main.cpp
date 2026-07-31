#include <QCoreApplication>
#include <QtWidgets/QApplication>
#include <QQmlApplicationEngine>
#include <QQuickStyle>
#include <QIcon>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);

    QCoreApplication::setOrganizationName(QStringLiteral("LibrAI Nexus"));
    QCoreApplication::setOrganizationDomain(QStringLiteral("librai-nexus.local"));
    QCoreApplication::setApplicationName(QStringLiteral("LibrAI Nexus"));
    QCoreApplication::setApplicationVersion(QStringLiteral("1.0.0"));
    app.setWindowIcon(QIcon(QStringLiteral(":/Resource/Images/logo_libr_ai_nexus.svg")));

    QQuickStyle::setStyle(QStringLiteral("Basic"));

    QQmlApplicationEngine engine;
    QObject::connect(
        &engine,
        &QQmlApplicationEngine::objectCreationFailed,
        &app,
        []() { QCoreApplication::exit(-1); },
        Qt::QueuedConnection);

    engine.loadFromModule(QStringLiteral("LibrAI_Nexus"), QStringLiteral("Main"));

    return app.exec();
}
