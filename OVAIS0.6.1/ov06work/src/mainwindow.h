#pragma once

#include <QMainWindow>
#include <QString>
#include <QStringList>
#include <QVector>
#include <QThreadPool>

class QLabel;
class QPushButton;
class QProgressBar;
class QTableWidget;
class QTreeWidget;
class QDoubleSpinBox;
class QThread;
class QListWidget;
class QSlider;

struct DecorGroup {
    QString name;
    QStringList files;
};

struct RoomGroup {
    QString name;
    QVector<DecorGroup> decors;
};

class MainWindow final : public QMainWindow
{
    Q_OBJECT
public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

private slots:
    void chooseFolder();
    void scanFolder();
    void analyzeBackgrounds();
    void exportGroups();
    void clearSelectedGroup();
    void mergeSelectedGroups();
    void undoGroupEdit();
    void openSelectedPhoto();
    void updateGroupPreview();

private:
    void buildInterface();
    void setStatus(const QString &message);
    void showGroups();

    QLabel *folderValue_ = nullptr;
    QLabel *photoCount_ = nullptr;
    QLabel *groupCount_ = nullptr;
    QLabel *statusLabel_ = nullptr;
    QProgressBar *progress_ = nullptr;
    QTableWidget *fileTable_ = nullptr;
    QTreeWidget *groupTree_ = nullptr;
    QListWidget *previewList_ = nullptr;
    QSlider *thresholdSlider_ = nullptr;
    QPushButton *clearGroupButton_ = nullptr;
    QPushButton *mergeGroupsButton_ = nullptr;
    QPushButton *undoButton_ = nullptr;
    QPushButton *openPhotoButton_ = nullptr;
    QDoubleSpinBox *threshold_ = nullptr;
    QPushButton *analyzeButton_ = nullptr;
    QPushButton *exportButton_ = nullptr;
    QPushButton *scanButton_ = nullptr;
    QThread *analysisThread_ = nullptr;
    QThreadPool previewPool_;
    int previewRequestId_ = 0;

    QString folderPath_;
    QStringList photoFiles_;
    QVector<RoomGroup> groups_;
    QVector<QVector<RoomGroup>> editHistory_;
};
