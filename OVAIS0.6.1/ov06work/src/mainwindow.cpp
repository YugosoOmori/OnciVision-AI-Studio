#include "mainwindow.h"
#include "backgroundgrouper.h"

#include <QDir>
#include <QDirIterator>
#include <QFileDialog>
#include <QFileInfo>
#include <QFrame>
#include <QHeaderView>
#include <QLabel>
#include <QProgressBar>
#include <QPushButton>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QWidget>
#include <QAbstractItemView>
#include <QTreeWidget>
#include <QTreeWidgetItem>
#include <QDoubleSpinBox>
#include <QMessageBox>
#include <QFile>
#include <QApplication>
#include <QDateTime>
#include <QDir>
#include <QSet>
#include <QThread>
#include <QMetaObject>
#include <QPointer>
#include <QScrollArea>
#include <QSizePolicy>
#include <QListWidget>
#include <QListView>
#include <QIcon>
#include <QSlider>
#include <QDesktopServices>
#include <QUrl>
#include <QSignalBlocker>
#include <QImageReader>
#include <QImage>
#include <QPixmap>
#include <QRunnable>
#include <QtMath>
#include <functional>
#include <algorithm>
#include <QRegularExpression>

namespace {
bool isPhotoFile(const QString &path)
{
    const QString ext = QFileInfo(path).suffix().toLower();
    return ext == "arw" || ext == "jpg" || ext == "jpeg" ||
           ext == "png" || ext == "tif" || ext == "tiff" ||
           ext == "dng" || ext == "heic" || ext == "bmp";
}

QString safeFolderName(QString name)
{
    name.replace(QRegularExpression(R"([<>:"/\\|?*])"), "_");
    name = name.trimmed();
    while (name.endsWith('.')) name.chop(1);
    return name.isEmpty() ? QString("Fara_nume") : name;
}
}

MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent)
{
    previewPool_.setMaxThreadCount(2);
    previewPool_.setExpiryTimeout(15000);
    buildInterface();
    setWindowTitle("OnciVision AI Studio");
    resize(1280, 850);
    setMinimumSize(1000, 700);
}

MainWindow::~MainWindow()
{
    if (analysisThread_ && analysisThread_->isRunning())
        analysisThread_->wait();
    ++previewRequestId_;
    previewPool_.waitForDone();
}

void MainWindow::buildInterface()
{
    setStyleSheet(R"(
        QMainWindow, QWidget#central { background:#101010; color:#F4F1EB; }
        QLabel { color:#F4F1EB; }
        QFrame#sidebar { background:#080808; border-right:1px solid #2B2B2B; }
        QFrame#panel { background:#191919; border:1px solid #303030; border-radius:12px; }
        QLabel#brand { color:#C8A96E; font-size:19px; font-weight:700; letter-spacing:1px; }
        QLabel#eyebrow { color:#A7A29A; font-size:10px; font-weight:700; letter-spacing:2px; }
        QLabel#heading { color:#F4F1EB; font-size:27px; font-weight:650; }
        QLabel#muted { color:#A7A29A; }
        QPushButton { background:#292929; color:#F4F1EB; border:1px solid #414141;
                      border-radius:8px; padding:10px 16px; font-weight:600; }
        QPushButton:hover { border-color:#C8A96E; background:#33302A; }
        QPushButton#primary { background:#C8A96E; color:#111; border:none;
                              padding:12px 22px; font-weight:700; }
        QPushButton#primary:hover { background:#D7B97D; }
        QPushButton:disabled { color:#777; background:#252525; }
        QProgressBar { background:#303030; border:none; border-radius:5px; height:9px; }
        QProgressBar::chunk { background:#C8A96E; border-radius:5px; }
        QTableWidget, QTreeWidget { background:#171717; alternate-background-color:#202020;
                       color:#F4F1EB; border:1px solid #303030; border-radius:8px;
                       gridline-color:#303030; }
        QHeaderView::section { background:#252525; color:#C8A96E; padding:9px;
                               border:none; font-weight:700; }
        QTableWidget::item, QTreeWidget::item { padding:6px; }
        QDoubleSpinBox { background:#252525; color:#F4F1EB; border:1px solid #414141;
                         border-radius:6px; padding:7px; }
    )");

    auto *central = new QWidget(this);
    central->setObjectName("central");
    auto *root = new QHBoxLayout(central);
    root->setContentsMargins(0,0,0,0);
    root->setSpacing(0);

    auto *sidebar = new QFrame;
    sidebar->setObjectName("sidebar");
    sidebar->setFixedWidth(235);
    auto *side = new QVBoxLayout(sidebar);
    side->setContentsMargins(18,26,18,20);
    side->setSpacing(10);

    auto *brand = new QLabel("◉  ONCIVISION");
    brand->setObjectName("brand");
    side->addWidget(brand);
    auto *sub = new QLabel("AI STUDIO");
    sub->setObjectName("eyebrow");
    sub->setContentsMargins(39,0,0,18);
    side->addWidget(sub);

    const QStringList navNames = {"  ◈   Dashboard", "  ▦   Organizare AI",
                                  "  ▤   Grupuri foto", "  ◷   Activitate"};
    for (int i = 0; i < navNames.size(); ++i) {
        auto *b = new QPushButton(navNames.at(i));
        b->setCheckable(false);
        b->setFlat(true);
        side->addWidget(b);
        if (i == 2) {
            connect(b, &QPushButton::clicked, this, [this]() {
                if (groupTree_) groupTree_->setFocus();
                setStatus("Grupurile analizate sunt afișate în secțiunea GRUPURI FOTO.");
            });
        }
    }
    side->addStretch();
    auto *version = new QLabel("ONCIVISION AI STUDIO\nPrototip desktop · v0.3 experimental");
    version->setStyleSheet("color:#77736D; font-size:10px;");
    side->addWidget(version);
    root->addWidget(sidebar);

    auto *scrollArea = new QScrollArea;
    scrollArea->setWidgetResizable(true);
    scrollArea->setFrameShape(QFrame::NoFrame);
    scrollArea->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    scrollArea->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    scrollArea->setStyleSheet("QScrollArea { background:#101010; border:none; }");

    auto *content = new QWidget;
    content->setMinimumWidth(720);
    auto *main = new QVBoxLayout(content);
    main->setContentsMargins(34,28,34,28);
    main->setSpacing(14);

    auto *top = new QHBoxLayout;
    auto *titleCol = new QVBoxLayout;
    auto *eyebrow = new QLabel("WORKSPACE / PHOTO ORGANIZATION");
    eyebrow->setObjectName("eyebrow");
    auto *heading = new QLabel("Organizarea fotografiilor");
    heading->setObjectName("heading");
    auto *intro = new QLabel("Inventariază și grupează fotografiile după asemănarea decorului din margini.");
    intro->setObjectName("muted");
    titleCol->addWidget(eyebrow);
    titleCol->addWidget(heading);
    titleCol->addWidget(intro);
    top->addLayout(titleCol);
    top->addStretch();
    auto *tag = new QLabel("LOCAL PROCESSING · EXPERIMENTAL");
    tag->setStyleSheet("color:#C8A96E; border:1px solid #5B4B2D; border-radius:10px; padding:8px 12px; font-size:10px; font-weight:700;");
    top->addWidget(tag,0,Qt::AlignTop);
    main->addLayout(top);

    auto *folderPanel = new QFrame;
    folderPanel->setObjectName("panel");
    auto *folderLayout = new QVBoxLayout(folderPanel);
    folderLayout->setContentsMargins(22,16,22,16);
    folderLayout->setSpacing(8);
    auto *folderTitle = new QLabel("FOLDERUL SURSĂ");
    folderTitle->setObjectName("eyebrow");
    folderLayout->addWidget(folderTitle);
    auto *folderRow = new QHBoxLayout;
    folderValue_ = new QLabel("Niciun folder selectat");
    folderValue_->setObjectName("muted");
    folderRow->addWidget(folderValue_,1);
    auto *browse = new QPushButton("Alege folder");
    connect(browse,&QPushButton::clicked,this,&MainWindow::chooseFolder);
    folderRow->addWidget(browse);
    folderLayout->addLayout(folderRow);
    auto *hint = new QLabel("JPG/PNG sunt analizate direct. ARW este inventariat, dar necesită decodor RAW LibRaw pentru analiză vizuală.");
    hint->setObjectName("muted");
    hint->setWordWrap(true);
    folderLayout->addWidget(hint);
    main->addWidget(folderPanel);

    auto *stats = new QGridLayout;
    stats->setHorizontalSpacing(14);
    auto makeStat = [](const QString &label,const QString &value,QLabel **valueLabel) {
        auto *card = new QFrame;
        card->setObjectName("panel");
        auto *layout = new QVBoxLayout(card);
        layout->setContentsMargins(18,12,18,12);
        auto *name = new QLabel(label);
        name->setObjectName("muted");
        name->setStyleSheet("font-size:10px; font-weight:700;");
        auto *number = new QLabel(value);
        number->setStyleSheet("font-size:24px; font-weight:700; color:#C8A96E;");
        layout->addWidget(name);
        layout->addWidget(number);
        *valueLabel = number;
        return card;
    };
    QLabel *unusedAnalysis = nullptr;
    stats->addWidget(makeStat("FOTOGRAFII GĂSITE","—",&photoCount_),0,0);
    stats->addWidget(makeStat("GRUPURI IDENTIFICATE","—",&groupCount_),0,1);
    stats->addWidget(makeStat("METODĂ","Decor · margini",&unusedAnalysis),0,2);
    main->addLayout(stats);

    auto *actionPanel = new QFrame;
    actionPanel->setObjectName("panel");
    auto *actionLayout = new QVBoxLayout(actionPanel);
    actionLayout->setContentsMargins(22,14,22,14);
    actionLayout->setSpacing(9);
    auto *actionHeader = new QHBoxLayout;
    auto *actionTitle = new QLabel("ANALIZĂ ȘI GRUPARE");
    actionTitle->setObjectName("eyebrow");
    actionHeader->addWidget(actionTitle);
    actionHeader->addStretch();
    actionHeader->addWidget(new QLabel("Sensibilitate:"));
    threshold_ = new QDoubleSpinBox;
    threshold_->setRange(0.005,0.150);
    threshold_->setDecimals(3);
    threshold_->setSingleStep(0.005);
    threshold_->setValue(0.035);
    threshold_->setToolTip("Prag de similaritate: spre dreapta crește valoarea și gruparea devine mai permisivă; spre stânga scade valoarea și gruparea devine mai strictă.");
    thresholdSlider_ = new QSlider(Qt::Horizontal);
    thresholdSlider_->setRange(5, 150);
    thresholdSlider_->setValue(35);
    thresholdSlider_->setFixedWidth(150);
    thresholdSlider_->setInvertedAppearance(false);
    thresholdSlider_->setInvertedControls(false);
    thresholdSlider_->setToolTip("Stânga = prag mai mic / grupuri mai stricte. Dreapta = prag mai mare / grupuri mai permisive.");
    connect(thresholdSlider_, &QSlider::valueChanged, this, [this](int value) {
        const QSignalBlocker blocker(threshold_);
        threshold_->setValue(value / 1000.0);
    });
    connect(threshold_, qOverload<double>(&QDoubleSpinBox::valueChanged), this, [this](double value) {
        const QSignalBlocker blocker(thresholdSlider_);
        thresholdSlider_->setValue(qRound(value * 1000.0));
    });
    actionHeader->addWidget(thresholdSlider_);
    actionHeader->addWidget(threshold_);
    scanButton_ = new QPushButton("START SCANARE");
    connect(scanButton_,&QPushButton::clicked,this,&MainWindow::scanFolder);
    actionHeader->addWidget(scanButton_);
    analyzeButton_ = new QPushButton("ANALIZEAZĂ FUNDALURILE");
    analyzeButton_->setObjectName("primary");
    analyzeButton_->setEnabled(false);
    connect(analyzeButton_,&QPushButton::clicked,this,&MainWindow::analyzeBackgrounds);
    actionHeader->addWidget(analyzeButton_);
    actionLayout->addLayout(actionHeader);
    progress_ = new QProgressBar;
    progress_->setRange(0,100);
    progress_->setValue(0);
    progress_->setTextVisible(false);
    actionLayout->addWidget(progress_);
    statusLabel_ = new QLabel("Selectează un folder și pornește scanarea.");
    statusLabel_->setObjectName("muted");
    statusLabel_->setWordWrap(true);
    actionLayout->addWidget(statusLabel_);
    main->addWidget(actionPanel);

    auto *fileTitle = new QLabel("FIȘIERE DETECTATE");
    fileTitle->setObjectName("eyebrow");
    main->addWidget(fileTitle);
    fileTable_ = new QTableWidget(0,3);
    fileTable_->setHorizontalHeaderLabels({"Nume fișier","Format","Dimensiune"});
    fileTable_->horizontalHeader()->setSectionResizeMode(0,QHeaderView::Stretch);
    fileTable_->horizontalHeader()->setSectionResizeMode(1,QHeaderView::ResizeToContents);
    fileTable_->horizontalHeader()->setSectionResizeMode(2,QHeaderView::ResizeToContents);
    fileTable_->verticalHeader()->setVisible(false);
    fileTable_->setAlternatingRowColors(true);
    fileTable_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    fileTable_->setSelectionBehavior(QAbstractItemView::SelectRows);
    fileTable_->setMaximumHeight(210);
    main->addWidget(fileTable_);

    auto *groupHeader = new QHBoxLayout;
    auto *groupTitle = new QLabel("GRUPURI FOTO");
    groupTitle->setObjectName("eyebrow");
    groupHeader->addWidget(groupTitle);
    groupHeader->addStretch();
    exportButton_ = new QPushButton("EXPORTĂ GRUPURILE ÎN FOLDERE");
    exportButton_->setEnabled(false);
    connect(exportButton_,&QPushButton::clicked,this,&MainWindow::exportGroups);
    groupHeader->addWidget(exportButton_);
    main->addLayout(groupHeader);

    auto *groupActions = new QHBoxLayout;
    clearGroupButton_ = new QPushButton("CLEAR GROUP → NECLASIFICATE");
    mergeGroupsButton_ = new QPushButton("MERGE GROUPS SELECTATE");
    undoButton_ = new QPushButton("UNDO");
    openPhotoButton_ = new QPushButton("DESCHIDE FOTOGRAFIA");
    clearGroupButton_->setEnabled(false);
    mergeGroupsButton_->setEnabled(false);
    undoButton_->setEnabled(false);
    openPhotoButton_->setEnabled(false);
    connect(clearGroupButton_, &QPushButton::clicked, this, &MainWindow::clearSelectedGroup);
    connect(mergeGroupsButton_, &QPushButton::clicked, this, &MainWindow::mergeSelectedGroups);
    connect(undoButton_, &QPushButton::clicked, this, &MainWindow::undoGroupEdit);
    connect(openPhotoButton_, &QPushButton::clicked, this, &MainWindow::openSelectedPhoto);
    groupActions->addWidget(clearGroupButton_);
    groupActions->addWidget(mergeGroupsButton_);
    groupActions->addWidget(undoButton_);
    groupActions->addStretch();
    groupActions->addWidget(openPhotoButton_);
    main->addLayout(groupActions);

    groupTree_ = new QTreeWidget;
    groupTree_->setHeaderLabels({"Grup / fotografie","Număr"});
    groupTree_->header()->setSectionResizeMode(0,QHeaderView::Stretch);
    groupTree_->header()->setSectionResizeMode(1,QHeaderView::ResizeToContents);
    groupTree_->setAlternatingRowColors(true);
    groupTree_->setMinimumHeight(300);
    groupTree_->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    groupTree_->setSelectionMode(QAbstractItemView::ExtendedSelection);
    groupTree_->setMinimumHeight(260);
    connect(groupTree_, &QTreeWidget::itemSelectionChanged, this, [this]() {
        updateGroupPreview();
        const auto selected = groupTree_->selectedItems();
        int groupSelections = 0;
        for (auto *item : selected)
            if (item->parent() == nullptr) ++groupSelections;
        clearGroupButton_->setEnabled(groupSelections == 1 && selected.size() == 1);
        mergeGroupsButton_->setEnabled(groupSelections >= 2 && groupSelections == selected.size());
    });
    connect(groupTree_, &QTreeWidget::itemDoubleClicked, this, [this](QTreeWidgetItem *item, int) {
        if (item && item->parent())
            QDesktopServices::openUrl(QUrl::fromLocalFile(item->toolTip(0)));
        else if (item)
            item->setExpanded(!item->isExpanded());
    });
    connect(groupTree_, &QTreeWidget::itemExpanded, this, [this](QTreeWidgetItem *item) {
        if (item && item == groupTree_->currentItem()) updateGroupPreview();
    });
    main->addWidget(groupTree_);

    auto *previewTitle = new QLabel("PREVIZUALIZARE FOTOGRAFII · DUBLU-CLICK PENTRU DESCHIDERE");
    previewTitle->setObjectName("eyebrow");
    main->addWidget(previewTitle);
    previewList_ = new QListWidget;
    previewList_->setViewMode(QListView::IconMode);
    previewList_->setFlow(QListView::LeftToRight);
    previewList_->setWrapping(true);
    previewList_->setResizeMode(QListView::Adjust);
    previewList_->setMovement(QListView::Static);
    previewList_->setIconSize(QSize(132, 92));
    previewList_->setGridSize(QSize(158, 132));
    previewList_->setSelectionMode(QAbstractItemView::SingleSelection);
    previewList_->setMinimumHeight(220);
    previewList_->setStyleSheet("QListWidget { background:#171717; border:1px solid #303030; border-radius:8px; } QListWidget::item { padding:5px; }");
    connect(previewList_, &QListWidget::itemDoubleClicked, this, [this](QListWidgetItem *item) {
        if (item) QDesktopServices::openUrl(QUrl::fromLocalFile(item->data(Qt::UserRole).toString()));
    });
    connect(previewList_, &QListWidget::itemSelectionChanged, this, [this]() {
        openPhotoButton_->setEnabled(previewList_->currentItem() != nullptr);
    });
    main->addWidget(previewList_);

    scrollArea->setWidget(content);
    root->addWidget(scrollArea,1);
    setCentralWidget(central);
}

void MainWindow::chooseFolder()
{
    const QString folder = QFileDialog::getExistingDirectory(
        this,"Alege folderul cu fotografii",folderPath_.isEmpty()?QDir::homePath():folderPath_);
    if (folder.isEmpty()) return;
    folderPath_ = folder;
    folderValue_->setText(QDir::toNativeSeparators(folderPath_));
    folderValue_->setToolTip(folderPath_);
    photoFiles_.clear();
    groups_.clear();
    editHistory_.clear();
    fileTable_->setRowCount(0);
    groupTree_->clear();
    previewList_->clear();
    openPhotoButton_->setEnabled(false);
    clearGroupButton_->setEnabled(false);
    mergeGroupsButton_->setEnabled(false);
    undoButton_->setEnabled(false);
    photoCount_->setText("—");
    groupCount_->setText("—");
    progress_->setValue(0);
    analyzeButton_->setEnabled(false);
    exportButton_->setEnabled(false);
    setStatus("Folder selectat. Apasă START SCANARE.");
}

void MainWindow::scanFolder()
{
    if (folderPath_.isEmpty()) {
        setStatus("Selectează mai întâi folderul sursă.");
        return;
    }

    photoFiles_.clear();
    groups_.clear();
    editHistory_.clear();
    groupTree_->clear();
    previewList_->clear();
    openPhotoButton_->setEnabled(false);
    clearGroupButton_->setEnabled(false);
    mergeGroupsButton_->setEnabled(false);
    undoButton_->setEnabled(false);
    fileTable_->setRowCount(0);

    QDirIterator it(folderPath_,QDir::Files,QDirIterator::Subdirectories);
    while (it.hasNext()) {
        const QString path = it.next();
        if (isPhotoFile(path)) photoFiles_.append(path);
    }
    photoFiles_.sort(Qt::CaseInsensitive);

    photoCount_->setText(QString::number(photoFiles_.size()));
    progress_->setValue(100);
    const int limit = static_cast<int>(qMin<qsizetype>(photoFiles_.size(), 500));
    fileTable_->setRowCount(limit);
    for (int row=0; row<limit; ++row) {
        const QFileInfo info(photoFiles_.at(row));
        fileTable_->setItem(row,0,new QTableWidgetItem(info.fileName()));
        fileTable_->setItem(row,1,new QTableWidgetItem(info.suffix().toUpper()));
        const double mb = static_cast<double>(info.size())/(1024.0*1024.0);
        fileTable_->setItem(row,2,new QTableWidgetItem(QString::number(mb,'f',1)+" MB"));
    }

    analyzeButton_->setEnabled(!photoFiles_.isEmpty());
    exportButton_->setEnabled(false);
    groupCount_->setText("—");
    setStatus(QString("Inventariere terminată: %1 fotografii. Poți porni analiza experimentală a fundalurilor.")
              .arg(photoFiles_.size()));
}

void MainWindow::analyzeBackgrounds()
{
    if (photoFiles_.isEmpty()) {
        setStatus("Scanează mai întâi un folder cu fotografii.");
        return;
    }
    if (analysisThread_ && analysisThread_->isRunning()) {
        setStatus("Analiza este deja în desfășurare.");
        return;
    }

    const QStringList files = photoFiles_;
    const double threshold = threshold_->value();

    analyzeButton_->setEnabled(false);
    scanButton_->setEnabled(false);
    exportButton_->setEnabled(false);
    threshold_->setEnabled(false);
    thresholdSlider_->setEnabled(false);
    progress_->setRange(0, 100);
    progress_->setValue(0);
    setStatus(QString("Analiză pornită în fundal: 0 din %1 fotografii. Interfața rămâne disponibilă.")
              .arg(files.size()));

    QPointer<MainWindow> guard(this);
    analysisThread_ = QThread::create([guard, files, threshold]() {
        QStringList warnings;
        const auto roomGroups = BackgroundGrouper::groupHierarchical(
            files, threshold, &warnings,
            [guard](int value) {
                if (!guard) return;
                QMetaObject::invokeMethod(guard, [guard, value]() {
                    if (!guard) return;
                    guard->progress_->setValue(value);
                    guard->setStatus(QString("Analizez încăperile și decorurile... %1%").arg(value));
                }, Qt::QueuedConnection);
            });

        if (!guard) return;
        QMetaObject::invokeMethod(guard, [guard, files, roomGroups, warnings]() {
            if (!guard) return;

            guard->groups_.clear();
            guard->editHistory_.clear();
            int roomNumber = 1;
            int decodedCount = 0;
            for (const RoomCluster &roomCluster : roomGroups) {
                RoomGroup room;
                room.name = roomCluster.name.isEmpty()
                    ? QString("Încăpere %1").arg(roomNumber++, 2, 10, QChar('0'))
                    : roomCluster.name;
                int decorNumber = 1;
                for (const DecorCluster &decorCluster : roomCluster.decors) {
                    DecorGroup decor;
                    decor.name = decorCluster.name.isEmpty()
                        ? QString("Decor %1").arg(decorNumber++, 2, 10, QChar('0'))
                        : decorCluster.name;
                    for (int photoIndex : decorCluster.photoIndices) {
                        if (photoIndex >= 0 && photoIndex < files.size())
                            decor.files.append(files.at(photoIndex));
                    }
                    decodedCount += decor.files.size();
                    if (!decor.files.isEmpty()) room.decors.append(decor);
                }
                if (!room.decors.isEmpty()) guard->groups_.append(room);
            }

            guard->progress_->setValue(100);
            guard->showGroups();
            guard->exportButton_->setEnabled(!guard->groups_.isEmpty());
            guard->analyzeButton_->setEnabled(!files.isEmpty());
            guard->scanButton_->setEnabled(true);
            guard->threshold_->setEnabled(true);
            guard->thresholdSlider_->setEnabled(true);

            QString msg = QString("Analiză terminată: %1 încăperi, %2 decoruri, %3 fotografii grupate.")
                              .arg(guard->groups_.size())
                              .arg([&guard]() { int n=0; for (const auto &r : guard->groups_) n += r.decors.size(); return n; }())
                              .arg(decodedCount);
            if (!warnings.isEmpty())
                msg += QString(" %1 fișiere nu au putut fi decodate (ARW/HEIC pot necesita suport suplimentar).")
                           .arg(warnings.size());
            guard->setStatus(msg);
        }, Qt::QueuedConnection);
    });

    connect(analysisThread_, &QThread::finished, this, [this]() {
        if (analysisThread_) {
            analysisThread_->deleteLater();
            analysisThread_ = nullptr;
        }
    });
    analysisThread_->start();
}

void MainWindow::showGroups()
{
    groupTree_->clear();
    int totalDecors = 0;
    int totalPhotos = 0;
    for (const auto &room : groups_) {
        auto *roomItem = new QTreeWidgetItem(groupTree_);
        roomItem->setText(0, room.name);
        int roomPhotos = 0;
        totalDecors += room.decors.size();
        for (const auto &decor : room.decors) {
            auto *decorItem = new QTreeWidgetItem(roomItem);
            decorItem->setText(0, decor.name);
            decorItem->setText(1, QString::number(decor.files.size()));
            roomPhotos += decor.files.size();
            for (const QString &file : decor.files) {
                auto *photoItem = new QTreeWidgetItem(decorItem);
                photoItem->setText(0, QFileInfo(file).fileName());
                photoItem->setToolTip(0, file);
                photoItem->setData(0, Qt::UserRole, file);
            }
        }
        roomItem->setText(1, QString::number(roomPhotos));
        totalPhotos += roomPhotos;
        roomItem->setExpanded(false);
    }
    groupCount_->setText(QString("%1 încăperi / %2 decoruri").arg(groups_.size()).arg(totalDecors));
    Q_UNUSED(totalPhotos);
    undoButton_->setEnabled(!editHistory_.isEmpty());
    updateGroupPreview();
}

void MainWindow::updateGroupPreview()
{
    if (!previewList_) return;

    const int requestId = ++previewRequestId_;
    previewList_->clear();
    openPhotoButton_->setEnabled(false);

    QStringList files;
    const auto selected = groupTree_->selectedItems();
    if (!selected.isEmpty()) {
        QTreeWidgetItem *item = selected.first();
        std::function<void(QTreeWidgetItem*)> appendPhotos = [&](QTreeWidgetItem *node) {
            if (!node) return;
            if (node->childCount() == 0) {
                const QString path = node->data(0, Qt::UserRole).toString();
                if (!path.isEmpty()) files.append(path);
                return;
            }
            for (int i = 0; i < node->childCount(); ++i) appendPhotos(node->child(i));
        };
        appendPhotos(item);
    }
    files.removeAll(QString());
    if (files.isEmpty()) return;

    // Decode thumbnails away from the GUI thread. Limit the visible batch so
    // expanding a large group cannot allocate hundreds of full-size images.
    constexpr int previewLimit = 36;
    const int count = qMin(files.size(), previewLimit);
    const QStringList batch = files.mid(0, count);

    auto *loading = new QListWidgetItem("Se încarcă previzualizările...", previewList_);
    loading->setFlags(Qt::NoItemFlags);

    QPointer<MainWindow> guard(this);
    previewPool_.start(QRunnable::create([guard, requestId, batch, total = files.size()]() {
        QVector<QImage> images;
        images.reserve(batch.size());
        for (const QString &file : batch) {
            QImageReader reader(file);
            reader.setAutoTransform(true);
            reader.setScaledSize(QSize(180, 125));
            reader.setDecideFormatFromContent(true);
            images.append(reader.read());
        }

        if (!guard) return;
        QMetaObject::invokeMethod(guard, [guard, requestId, batch, total, images]() {
            if (!guard || requestId != guard->previewRequestId_ || !guard->previewList_)
                return; // Ignore results for a group the user has since changed.

            guard->previewList_->clear();
            for (int i = 0; i < batch.size(); ++i) {
                const QString &file = batch.at(i);
                const QImage &image = images.at(i);
                QIcon icon;
                if (!image.isNull()) icon = QIcon(QPixmap::fromImage(image));
                auto *entry = new QListWidgetItem(icon, QFileInfo(file).fileName(), guard->previewList_);
                entry->setData(Qt::UserRole, file);
                entry->setToolTip(file + (image.isNull()
                    ? "\nPrevizualizarea nu este disponibilă pentru acest format. Dublu-click încearcă deschiderea fișierului."
                    : "\nDublu-click pentru deschidere."));
            }
            if (total > batch.size()) {
                auto *more = new QListWidgetItem(
                    QString("+ încă %1 fotografii (previzualizare limitată pentru performanță)")
                        .arg(total - batch.size()), guard->previewList_);
                more->setFlags(Qt::NoItemFlags);
            }
        }, Qt::QueuedConnection);
    }));
}

void MainWindow::clearSelectedGroup()
{
    const auto selected = groupTree_->selectedItems();
    if (selected.size() != 1 || selected.first()->parent()) return;
    const QString roomName = selected.first()->text(0);
    int index = -1;
    for (int i = 0; i < groups_.size(); ++i)
        if (groups_[i].name == roomName) { index = i; break; }
    if (index < 0) return;

    int photoCount = 0;
    for (const auto &decor : groups_[index].decors) photoCount += decor.files.size();
    if (QMessageBox::question(this, "Mută încăperea",
        QString("Muți cele %1 fotografii din %2 în NECLASIFICATE?").arg(photoCount).arg(roomName)) != QMessageBox::Yes)
        return;

    editHistory_.append(groups_);
    QStringList moved;
    for (const auto &decor : groups_[index].decors)
        for (const QString &file : decor.files)
            if (!moved.contains(file)) moved.append(file);
    groups_.removeAt(index);

    int unclassified = -1;
    for (int i = 0; i < groups_.size(); ++i)
        if (groups_[i].name == "Neclasificate") { unclassified = i; break; }
    if (unclassified < 0) {
        RoomGroup room; room.name = "Neclasificate";
        DecorGroup decor; decor.name = "Neclasificate";
        room.decors.append(decor);
        groups_.append(room);
        unclassified = groups_.size() - 1;
    }
    if (groups_[unclassified].decors.isEmpty()) {
        DecorGroup decor; decor.name = "Neclasificate";
        groups_[unclassified].decors.append(decor);
    }
    for (const QString &file : moved)
        if (!groups_[unclassified].decors[0].files.contains(file))
            groups_[unclassified].decors[0].files.append(file);
    showGroups();
    setStatus(QString("%1 fotografii mutate în Neclasificate.").arg(moved.size()));
}

void MainWindow::mergeSelectedGroups()
{
    const auto selected = groupTree_->selectedItems();
    QVector<int> indices;
    for (auto *item : selected) {
        if (item->parent()) return; // Merge is currently available only at room level.
        for (int i = 0; i < groups_.size(); ++i)
            if (groups_[i].name == item->text(0)) { if (!indices.contains(i)) indices.append(i); break; }
    }
    if (indices.size() < 2) return;
    std::sort(indices.begin(), indices.end());
    const QString targetName = groups_[indices.first()].name;
    if (QMessageBox::question(this, "Unește încăperile",
        QString("Unești %1 încăperi în %2? Decorurile vor fi păstrate ca subgrupuri.")
            .arg(indices.size()).arg(targetName)) != QMessageBox::Yes) return;

    editHistory_.append(groups_);
    for (int n = indices.size() - 1; n >= 1; --n) {
        const int sourceIndex = indices[n];
        for (const auto &decor : groups_[sourceIndex].decors)
            groups_[indices.first()].decors.append(decor);
        groups_.removeAt(sourceIndex);
    }
    showGroups();
    setStatus(QString("Încăperile selectate au fost unite în %1.").arg(targetName));
}

void MainWindow::undoGroupEdit()
{
    if (editHistory_.isEmpty()) return;
    groups_=editHistory_.takeLast();
    showGroups();
    setStatus("Ultima modificare manuală a grupurilor a fost anulată.");
}

void MainWindow::openSelectedPhoto()
{
    auto *item=previewList_->currentItem();
    if (!item) return;
    const QString path=item->data(Qt::UserRole).toString();
    if (!QDesktopServices::openUrl(QUrl::fromLocalFile(path)))
        QMessageBox::warning(this,"Deschidere fotografie","Windows nu a putut deschide fișierul selectat.");
}

void MainWindow::exportGroups()
{
    if (groups_.isEmpty()) return;
    const QString destination = QFileDialog::getExistingDirectory(
        this,"Alege folderul în care salvez grupurile",QDir::homePath());
    if (destination.isEmpty()) return;

    const QString rootName = "OnciVision_Grupuri_" + QDateTime::currentDateTime().toString("yyyyMMdd_HHmmss");
    QDir output(destination);
    if (!output.mkdir(rootName)) {
        QMessageBox::warning(this,"Export","Nu am putut crea folderul de export.");
        return;
    }
    const QString outputRoot = output.filePath(rootName);
    int copied = 0;
    QStringList errors;

    for (const auto &room : groups_) {
        const QString safeRoomName = safeFolderName(room.name);
        QDir outputRoomRoot(outputRoot);
        if (!outputRoomRoot.mkdir(safeRoomName)) continue;
        const QString roomDir = outputRoomRoot.filePath(safeRoomName);
        QSet<QString> usedDecorFolderNames;
        for (const auto &decor : room.decors) {
            QString safeDecorName = safeFolderName(decor.name);
            if (usedDecorFolderNames.contains(safeDecorName)) {
                int suffix = 2;
                QString candidate;
                do { candidate = safeDecorName + "_" + QString::number(suffix++); }
                while (usedDecorFolderNames.contains(candidate));
                safeDecorName = candidate;
            }
            usedDecorFolderNames.insert(safeDecorName);
            QDir outputDecorRoot(roomDir);
            if (!outputDecorRoot.mkdir(safeDecorName)) continue;
            const QString targetDir = outputDecorRoot.filePath(safeDecorName);
            for (const QString &source : decor.files) {
                const QFileInfo info(source);
                QString target = QDir(targetDir).filePath(info.fileName());
                if (QFileInfo::exists(target)) {
                    const QString stem = info.completeBaseName();
                    target = QDir(targetDir).filePath(stem + "_" +
                        QString::number(copied + 1) + "." + info.suffix());
                }
                if (QFile::copy(source, target)) ++copied;
                else errors.append(info.fileName());
            }
        }
    }

    QString result = QString("Export terminat: %1 fotografii copiate în %2. Originalele au rămas nemodificate.")
                         .arg(copied).arg(outputRoot);
    if (!errors.isEmpty())
        result += QString(" Eșec la copiere pentru %1 fișiere.").arg(errors.size());
    QMessageBox::information(this,"Export grupuri",result);
    setStatus(result);
}

void MainWindow::setStatus(const QString &message)
{
    statusLabel_->setText(message);
}
