#pragma once
#include <QMainWindow>
#include <QString>

class QSlider;
class QPushButton;
class QLabel;
class QFileSystemWatcher;
class GLWidget;

class MainWindow : public QMainWindow {
        Q_OBJECT
    public:
        explicit MainWindow(QWidget* parent = nullptr);

    public slots:
        void updateFpsTitle(int fps);
        void updateScaleLabel(int val);

    private slots:
        void onStyleSheetChanged();
        void cycleDemoTheme();

    private:
        void loadStyleSheet();
        void applyTheme(int theme);
        void setupTitleBar();
        bool eventFilter(QObject* obj, QEvent* event) override;
#ifdef _WIN32
        bool nativeEvent(const QByteArray& eventType, void* message,
#if QT_VERSION_MAJOR >= 6
                         qintptr* result
#else
                         long* result
#endif
                        ) override;
#endif

        // .ui 中定义的控件（由 setupUi() 创建）
        GLWidget*  m_glWidget  = nullptr;
        QSlider*   m_scaleSlider = nullptr;
        QPushButton* m_loadTexBtn  = nullptr;
        QPushButton* m_removeTexBtn = nullptr;
        QPushButton* m_toggleRotBtn = nullptr;
        QPushButton* m_viewToggleBtn = nullptr;
        QPushButton* m_minBtn  = nullptr;
        QPushButton* m_closeBtn  = nullptr;
        QPushButton* m_demoThemeBtn = nullptr;  // 热刷新演示按钮
        QLabel* m_scaleLabel  = nullptr;
        QLabel* m_fpsLabel  = nullptr;

        // QSS 热刷新
        QFileSystemWatcher* m_qssWatcher = nullptr;
        QString m_qssPath;   // 当前加载的 QSS 文件路径
        QString m_originalQss;   // 原始 QSS 内容（用于恢复）

        // 标题栏拖拽
        bool m_dragging = false;
        QPoint m_dragStart;
    };
