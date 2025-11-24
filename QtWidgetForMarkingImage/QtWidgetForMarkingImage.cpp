#include "QtWidgetForMarkingImage.h"

QtWidgetForMarkingImage::QtWidgetForMarkingImage(QWidget *parent)
    : QWidget(parent),
    setCustomSize{false},
    setCustomName{false}
{
    LOG.logMessege("app start", LogLevel::_INFO_);
    ui.setupUi(this);
    loadClassifirs();
    ui.widgetVideoTimeline->hide();
    connect(ui.rb_imageMode, &QRadioButton::released, this, &QtWidgetForMarkingImage::slot_updateInputType);
    connect(ui.rb_videoMode, &QRadioButton::released, this, &QtWidgetForMarkingImage::slot_updateInputType);

    connect(ui.widgetForImage, &QtGuiDisplay::newActivScale, this, &QtWidgetForMarkingImage::slot_updateScale);
    connect(ui.PB_chooseImage, SIGNAL(clicked()), this, SLOT(slot_chooseProcessedFiles()));
    connect(ui.PB_previousImage, SIGNAL(clicked()), this, SLOT(slot_previousImage()));
    connect(ui.PB_nextImage, SIGNAL(clicked()), this, SLOT(slot_nextImage()));

    connect(ui.cb_classes, &QComboBox::currentTextChanged, this, &QtWidgetForMarkingImage::slot_changeTypes);
    connect(ui.PB_addRectangel, SIGNAL(clicked()), this, SLOT(slot_addMarkupObject()));
    connect(ui.PB_deleteRectangel, SIGNAL(clicked()), this, SLOT(slot_delRect()));
    connect(ui.PB_markingImage, SIGNAL(clicked()), this, SLOT(slot_markingAndSaveImage()));

    connect(ui.RB_customSize, SIGNAL(clicked()), this, SLOT(slot_changeSizeRB()));
    connect(ui.RB_originalSize, SIGNAL(clicked()), this, SLOT(slot_changeSizeRB()));
    connect(ui.LE_newHeigth, SIGNAL(textChanged(QString)), this, SLOT(slot_changeImageSize()));
    connect(ui.LE_newWidth, SIGNAL(textChanged(QString)), this, SLOT(slot_changeImageSize()));

    connect(ui.RB_originalName, SIGNAL(clicked()), this, SLOT(slot_changeSaveNameRB()));
    connect(ui.RB_customName, SIGNAL(clicked()), this, SLOT(slot_changeSaveNameRB()));
    connect(ui.le_saveDirectoryImage, SIGNAL(textChanged(QString)), this, SLOT(slot_setSaveDirectoryForImage(QString)));
    connect(ui.le_saveDirectoryLabel, SIGNAL(textChanged(QString)), this, SLOT(slot_setSaveDirectoryForLabel(QString)));
    connect(ui.LE_sequenceStart, SIGNAL(textChanged(QString)), this, SLOT(slot_changeStartIterator(QString)));
    connect(ui.pb_setSaveDirectoryForImage, SIGNAL(clicked()), this, SLOT(slot_chooseSaveDirectoryForImage()));
    connect(ui.pb_setSaveDirectoryForLabel, SIGNAL(clicked()), this, SLOT(slot_chooseSaveDirectoryForLabel()));

    connect(ui.widgetForImage, &QtGuiDisplay::newActivFigure, this, &QtWidgetForMarkingImage::slot_setActivMarkupObject);

    connect(ui.cb_classes, qOverload<int>(&QComboBox::currentIndexChanged), this, &QtWidgetForMarkingImage::slot_changeClassLabel);
    connect(ui.cb_types, qOverload<int>(&QComboBox::currentIndexChanged), this, &QtWidgetForMarkingImage::slot_changeTypeLabel);

    connect(ui.widgetVideoTimeline, &QVideoNavigation::changeFrameNumber, this, &QtWidgetForMarkingImage::slot_setActivFrame);
    connect(ui.pb_autoMapping, &QPushButton::clicked, this, &QtWidgetForMarkingImage::slot_enableDisableAutoMapping);

    ui.pb_changeType->hide();
    ui.PB_changeClassLabel->hide();
    ui.cb_useTraking->hide();
    ui.cb_leaveMarkup->hide();
    ui.pb_autoMapping->hide();

    ui.cb_types->hide();
}

QtWidgetForMarkingImage::~QtWidgetForMarkingImage()
{
    clearFileList();
    LOG.logMessege("app stop", LogLevel::_INFO_);
}

void QtWidgetForMarkingImage::slot_chooseProcessedFiles()
{
    if (activWorkMode == WorkMode::IMAGE)
    {
        chooseProcessedImages();
    }
    else if (activWorkMode == WorkMode::VIDEO)
    {
        chooseProcessedVideos();
    }
    if (quantityFiles > 0)
    {
        ui.PB_nextImage->setEnabled(true);
        ui.PB_previousImage->setEnabled(true);
        setActivFile(0);
    }
}

void QtWidgetForMarkingImage::initScrollArea_withFileNames(QStringList& const fileNames)
{
    clearFileList();
    filesNamesList = new QtWidgetsImageName[fileNames.size()];
    quantityFiles = fileNames.size();
    for (size_t i{ 0 }; i < quantityFiles; ++i)
    {
        connect(&filesNamesList[i], SIGNAL(mousePres(int)), this, SLOT(slot_activateImage(int)));
        filesNamesList[i].setImageName(fileNames[i]);
        filesNamesList[i].setId(i);
        ui.VL_withImageName->addWidget(&filesNamesList[i]);
    }
}

QString QtWidgetForMarkingImage::fileNameForMarkingImage(const QString pathName)
{
    size_t found{ static_cast<size_t>(pathName.lastIndexOf(".")) };
    QString fileName{ pathName.mid(0, found) + ".txt" };

    if (!saveDirektoryForLabel.isNull())
    {
        found = fileName.lastIndexOf("/");
        fileName = fileName.mid(found + 1);
        fileName = saveDirektoryForLabel + '/' + fileName;
    }
    return fileName;
}

QString QtWidgetForMarkingImage::fileNameForMarkingVideo(const QString pathName, const int frameNumber)
{
    size_t found{ static_cast<size_t>(pathName.lastIndexOf(".")) };
    QString fileName{ pathName.mid(0, found) };
    fileName += "_" + QString::number(frameNumber);
    fileName += ".txt";

    if (!saveDirektoryForLabel.isNull())
    {
        found = fileName.lastIndexOf("/");
        fileName = fileName.mid(found + 1);
        fileName = saveDirektoryForLabel + '/' + fileName;
    }
    return fileName;
}

void QtWidgetForMarkingImage::setActivFile(int const newActivFileId)
{
    isUpdateFrame = true;
    for (; markupObjects_.size() > 0;)
    {
        slot_delRect();
    }
    if (quantityFiles > 0)
    {
        filesNamesList[activFileId].setStyleSheet("");
        filesNamesList[newActivFileId].setStyleSheet("border : 1px solid red;");
        activFileId = newActivFileId;
        QString pathName{ filesNamesList[newActivFileId].getImageName() };
        QString markupFile{};
        cv::Mat loadImage{};
        try {
            if (activWorkMode == WorkMode::IMAGE)
            {
            loadImage = cv::imread(pathName.toLocal8Bit().toStdString());
                markupFile = fileNameForMarkingImage(pathName);
            }
            else if (activWorkMode == WorkMode::VIDEO)
            {
                loadImage = getFirstFrame(pathName);
                ui.widgetVideoTimeline->setVideo(pathName);
                markupFile = fileNameForMarkingVideo(pathName, 0);
            }
            if (!loadImage.empty())
            {
                activImage_.updateFrame(loadImage);
                activImage_.setStatusFrame(false);
                if (setCustomSize)
                    resizeActivImage();
                ui.widgetForImage->setActivFrame(activImage_);
                ui.widgetForImage->updateImage();
                loadMarking(markupFile);
            }
        }
        catch (...)
        {

        }
    }
    isUpdateFrame = false;
}

cv::Mat QtWidgetForMarkingImage::getFirstFrame(const QString videoName)
{
    cv::VideoCapture video{ videoName.toUtf8().toStdString() };
    cv::Mat outFrame{};
    if (video.isOpened())
    {
        video.set(cv::CAP_PROP_POS_FRAMES, 0);
        video >> outFrame;
        return outFrame;
    }
    else
    {
        throw QString("Failed to load video: " + videoName);
    }
}

void QtWidgetForMarkingImage::resizeActivImage()
{
    if (ui.LE_newHeigth->text() != "" && ui.LE_newWidth->text() != "")
    {
        QString newHeigth{ ui.LE_newHeigth->text() };
        QString newWidth{ ui.LE_newWidth->text() };
        cv::Mat buferImage{ activImage_.getMat() };
        cv::resize(buferImage, buferImage, cv::Size(newWidth.toInt(), newHeigth.toInt()));
        activImage_.updateFrame(buferImage);
    }
}

void QtWidgetForMarkingImage::saveMarking()
{
    QString saveNameForImage{ setSaveNameForImage() };
    QString saveNameForLabel{ setSaveNameForLabel(saveNameForImage) };

    QString tempFilename{ "temp.txt" };
    std::ofstream objectCoordinate(tempFilename.toStdString(), std::ios_base::out | std::ios_base::trunc);
    FigureRectangle* limitRect{};

    cv::Size imageSize{ activImage_.getMat().size() };
    for (size_t i{ }; i < markupObjects_.size(); ++i)
    {
        limitRect = markupObjects_[i].position;
        objectCoordinate << markupObjects_[i].getClass() << " " << static_cast<float>(limitRect->getWidth() / 2 + limitRect->getX()) / imageSize.width << " " << static_cast<float>(limitRect->getHeidth() / 2 + limitRect->getY()) / imageSize.height
            << " " << static_cast<float>(limitRect->getWidth()) / imageSize.width << " " << static_cast<float>(limitRect->getHeidth()) / imageSize.height << std::endl;
    }
    objectCoordinate.close();

    if (QFile::exists(saveNameForLabel)) {
        QFile::remove(saveNameForLabel);
    }

    QFile::copy(tempFilename, saveNameForLabel);
    QFile::remove(tempFilename);

    tempFilename = "temp.png";
    cv::imwrite(tempFilename.toStdString(), activImage_.getMat());
    QFile::copy(tempFilename, saveNameForImage);
    QFile::remove(tempFilename);
}

void QtWidgetForMarkingImage::slot_previousImage()
{
    if (activWorkMode == WorkMode::IMAGE)
    {
        if (activFileId != 0)
            setActivFile(activFileId - 1);
    }
    else if (activWorkMode == WorkMode::VIDEO)
    {
        if (ui.widgetVideoTimeline->previuFrame())
        {
            updateVideoFrame();
        }
        else
        {
            if (activFileId != 0)
                setActivFile(activFileId - 1);
        }
    }
}

void QtWidgetForMarkingImage::slot_nextImage()
{
    if (activWorkMode == WorkMode::IMAGE)
    {
        if (activFileId != quantityFiles - 1)
            setActivFile(activFileId + 1);
    }
    else if (activWorkMode == WorkMode::VIDEO)
    {
        if (ui.widgetVideoTimeline->nextFrame())
        {
            updateVideoFrame();
        }
        else
        {
            if (activFileId != quantityFiles - 1)
               setActivFile(activFileId + 1);
        }
    }
}

void QtWidgetForMarkingImage::slot_changeSizeRB()
{
    if (ui.RB_originalSize->isChecked())
    {
        ui.LE_newHeigth->setEnabled(false);
        ui.LE_newWidth->setEnabled(false);
        ui.label_customHeigth->setEnabled(false);
        ui.label_customWidth->setEnabled(false);
        setCustomSize = false;
    }
    else
    {
        ui.LE_newHeigth->setEnabled(true);
        ui.LE_newWidth->setEnabled(true);
        ui.label_customHeigth->setEnabled(true);
        ui.label_customWidth->setEnabled(true);
        setCustomSize = true;
    }
    setActivFile(activFileId);
}

QString QtWidgetForMarkingImage::setSaveNameForImage()
{ 
    QString saveName{};
    if (setCustomName)
    {
        if (ui.CB_customName->isChecked())
        {
            saveName = ui.LE_customName->text();
        }
        if (ui.CB_sequence->isChecked())
        {
            ui.LE_curentValue->setText(QString::number(sequenceIterator));
            saveName += QString::number(sequenceIterator);
            ++sequenceIterator;
        }
    }
    else
    {
        std::size_t found = filesNamesList[activFileId].getImageName().lastIndexOf("/");
        saveName = filesNamesList[activFileId].getImageName().mid(found + 1);
    }

    if (activWorkMode == WorkMode::VIDEO)
    {
        if (!setCustomName)
        {
            std::size_t found = saveName.lastIndexOf(".");
            saveName = saveName.mid(0, found);
        }
        saveName += "_" + QString::number(ui.widgetVideoTimeline->getActivFrameNumber());
        saveName += QString(".png");
    }

    if (!saveDirektoryForImage.isNull())
    {
        saveName = saveDirektoryForImage + QString("/") + saveName;
    }
    else
    {
        std::size_t found = filesNamesList[activFileId].getImageName().lastIndexOf("/");
        QString directory{ filesNamesList[activFileId].getImageName().mid(0, found + 1) };
        saveName = directory + saveName;
    }

    return saveName;
}

QString QtWidgetForMarkingImage::setSaveNameForLabel(const QString& imageName)
{
    QString saveName{ imageName };
    qsizetype found{ imageName.lastIndexOf(".") };
    saveName = saveName.mid(0, found);

    if (!saveDirektoryForLabel.isNull())
    {
        found = saveName.lastIndexOf("/");
        if (found != -1)
            saveName = saveName.mid(found, saveName.size());
        else
            saveName = "/" + saveName;
        saveName = saveDirektoryForLabel + saveName;
    }
    saveName += ".txt";
    return saveName;
}

QString QtWidgetForMarkingImage::getTempName(const QString& mainName)
{
    qsizetype found{ mainName.lastIndexOf("/\\") };
    return mainName.mid(0, found + 1);
}

void QtWidgetForMarkingImage::loadClassifirs()
{
    try {
        classLabels.setClassifier("classes/classes.txt");
        for (size_t i{}; i < classLabels.size(); ++i)
        {
            classLabels[i] = QString::fromUtf8(classLabels[i].c_str()).toLocal8Bit().toStdString();
            ui.cb_classes->addItem(QString::fromLocal8Bit(classLabels[i].c_str()));
            typeClasses[classLabels[i]].setClassifier("classes/" + classLabels[i] + ".txt");
        }
        ui.cb_types->clear();
        for (size_t i{}; i < typeClasses[classLabels[ui.cb_classes->currentIndex()]].size(); ++i)
        {
            ui.cb_types->addItem(QString::fromUtf8(typeClasses[classLabels[ui.cb_classes->currentIndex()]][i].c_str()));
        }
        LOG.logMessege("classifire load", LogLevel::_INFO_);
    }
    catch (std::string err)
    {
        LOG.logMessege(err, LogLevel::_ERROR_);
    }
}

void QtWidgetForMarkingImage::parsLineToOjectParams(const std::string& line, MarkupObject& object)
{
    std::stringstream ss(line);
    std::string temp;
    int i{ 0 };
    cv::Rect2f bbox{};
    while (std::getline(ss, temp, ' '))
    {
        switch (i)
        {
        case 0:
        {
            int classId{ std::atoi(temp.c_str()) };
            object.setClass(classId);
            ui.cb_classes->setCurrentIndex(classId);
            break;
        }
        case 1:
        {
            bbox.x = std::atof(temp.c_str());
            break;
        }
        case 2:
        {
            bbox.y = std::atof(temp.c_str());
            break;
        }
        case 3:
        {
            bbox.width = std::atof(temp.c_str());
            break;
        }
        case 4:
        {
            bbox.height = std::atof(temp.c_str());
            break;
        }
        case 5:
        {
            int typeId{ std::atoi(temp.c_str()) };
            object.setType(typeId);
            ui.cb_types->setCurrentIndex(typeId);
            break;
        }
        }
        ++i;
    }
    convertBboxToAbsluteCoordinate(bbox, activImage_.getMat().size());
    object.position->setRectangle(bbox.x, bbox.y, bbox.width, bbox.height);
}

void QtWidgetForMarkingImage::convertBboxToAbsluteCoordinate(cv::Rect2f& inputRect, const cv::Size2i imageSize)
{
    inputRect.width *= imageSize.width;
    inputRect.height *= imageSize.height;
    inputRect.x = inputRect.x * imageSize.width - inputRect.width / 2.0;
    inputRect.y = inputRect.y * imageSize.height - inputRect.height / 2.0;
}

void QtWidgetForMarkingImage::clearFileList()
{
    delete[] filesNamesList;
    filesNamesList = nullptr;
    quantityFiles = 0;
    activFileId = 0;
}

void QtWidgetForMarkingImage::chooseProcessedImages()
{
    QFileDialog fd{};
    QStringList imageNames{ fd.getOpenFileNames(this, "Images", "", tr("Images files (*.png *.jpg)")) };
    initScrollArea_withFileNames(imageNames);
}

void QtWidgetForMarkingImage::chooseProcessedVideos()
{
    QFileDialog fd{};
    QStringList videoNames{ fd.getOpenFileNames(this, "Video", "", tr("Videos files (*.avi *.mp4 *.mov)")) };
    initScrollArea_withFileNames(videoNames);
}

void QtWidgetForMarkingImage::updateVideoFrame()
{
    isUpdateFrame = true;

    QString pathName{ filesNamesList[activFileId].getImageName() };
    QString markupFile{};
    cv::Mat loadImage{ ui.widgetVideoTimeline->getActivFrame() };

    markupFile = fileNameForMarkingVideo(pathName, ui.widgetVideoTimeline->getActivFrameNumber());

    if (!loadImage.empty())
    {
        cv::Mat baseImage{};
        activImage_.getMat().copyTo(baseImage);
        activImage_.updateFrame(loadImage);
        activImage_.setStatusFrame(false);
        if (setCustomSize)
            resizeActivImage();
        ui.widgetForImage->setActivFrame(activImage_);
        ui.widgetForImage->updateImage();
        
        if (ui.cb_useTraking->isChecked())
        {
            for (qsizetype i{}; i < markupObjects_.size(); ++i)
                tracking(baseImage, activImage_.getMat(), markupObjects_[i]);
        }
        else if (!ui.cb_leaveMarkup->isChecked())
        {
            for (; markupObjects_.size() > 0;)
            {
                slot_delRect();
            }
        }
        loadMarking(markupFile);
    }

    isUpdateFrame = false;
}

void QtWidgetForMarkingImage::tracking(const cv::Mat& initImage, const cv::Mat& targetImage, MarkupObject& activObject)
{
    cv::Ptr<cv::Tracker> tracker{};
    cv::Rect baseRoi(activObject.position->getX(), activObject.position->getY(), activObject.position->getWidth(), activObject.position->getHeidth());
    tracker = cv::TrackerMIL::create();
    tracker->init(initImage, baseRoi);
    tracker->update(targetImage, baseRoi);
    activObject.position->setRectangle(baseRoi.x, baseRoi.y, baseRoi.width, baseRoi.height);
}

void QtWidgetForMarkingImage::loadMarking(const QString& fileName)
{
    std::ifstream fileWithMarks{ fileName.toStdWString(), std::ios::in};
    if (fileWithMarks.is_open())
    {
        for (; markupObjects_.size() > 0;)
        {
            slot_delRect();
        }
        std::string line{};
        while (std::getline(fileWithMarks, line))
        {
            activMarkupObject_ = markupObjects_.size();
            markupObjects_.push_back(MarkupObject());
            markupObjects_[activMarkupObject_].setPenScale(activPenScale);
            ui.widgetForImage->addRectangel(markupObjects_[activMarkupObject_].position);
            parsLineToOjectParams(line, markupObjects_[activMarkupObject_]);
        }
        if (markupObjects_.size() > 0)
        {
            ui.PB_deleteRectangel->setEnabled(true);
            markupObjects_[activMarkupObject_].setActiv(true);
            ui.widgetForImage->setActivFigure(activMarkupObject_);
        }
        fileWithMarks.close();
    }
}

void QtWidgetForMarkingImage::slot_changeSaveNameRB()
{
    if (ui.RB_originalName->isChecked())
    {
        ui.CB_customName->setEnabled(false);
        ui.CB_sequence->setEnabled(false);
        ui.LE_customName->setEnabled(false);
        ui.LE_sequenceStart->setEnabled(false);
        ui.label_startSequence->setEnabled(false);
        ui.label_curentValue->setEnabled(false);
        ui.LE_curentValue->setEnabled(false);
        setCustomName = false;
    }
    else
    {
        ui.CB_customName->setEnabled(true);
        ui.CB_sequence->setEnabled(true);
        ui.LE_customName->setEnabled(true);
        ui.LE_sequenceStart->setEnabled(true);
        ui.label_startSequence->setEnabled(true);
        ui.label_curentValue->setEnabled(true);
        ui.LE_curentValue->setEnabled(true);
        setCustomName = true;
        sequenceIterator = ui.LE_sequenceStart->text().toInt();
    }
}

void QtWidgetForMarkingImage::slot_activateImage(int i)
{
    setActivFile(i);
}

void QtWidgetForMarkingImage::slot_addMarkupObject()
{
    if (activMarkupObject_ != -1)
        markupObjects_[activMarkupObject_].setActiv(false);
    activMarkupObject_ = markupObjects_.size();
    markupObjects_.push_back(MarkupObject());
    markupObjects_[activMarkupObject_].setPenScale(activPenScale);
    
    markupObjects_[activMarkupObject_].setClass(ui.cb_classes->currentIndex());
    markupObjects_[activMarkupObject_].setType(ui.cb_types->currentIndex());
    markupObjects_[activMarkupObject_].setActiv(true);

    ui.widgetForImage->addRectangel(markupObjects_[activMarkupObject_].position);
    ui.widgetForImage->setActivFigure(activMarkupObject_);

    if (activMarkupObject_ == 0)
        ui.PB_deleteRectangel->setEnabled(true);
}

void QtWidgetForMarkingImage::slot_markingAndSaveImage()
{
    do {
        saveMarking();
        slot_nextImage();
        cv::waitKey(23);
    } while (autoMapping);
}

void QtWidgetForMarkingImage::slot_chooseSaveDirectoryForImage()
{
    QFileDialog fd{};
    QString directoryName{ fd.getExistingDirectory(this, "Marked images", "") };
    ui.le_saveDirectoryImage->setText(directoryName);
    if(ui.le_saveDirectoryLabel->text().size() ==0 )
        ui.le_saveDirectoryLabel->setText(directoryName);
}

void QtWidgetForMarkingImage::slot_chooseSaveDirectoryForLabel()
{
    QFileDialog fd{};
    QString directoryName{ fd.getExistingDirectory(this, "Image's label", "") };
    ui.le_saveDirectoryLabel->setText(directoryName);
}

void QtWidgetForMarkingImage::slot_changeStartIterator(QString start)
{
    sequenceIterator = start.toInt();
}

void QtWidgetForMarkingImage::slot_setSaveDirectoryForImage(QString directory)
{
    saveDirektoryForImage = directory;
}

void QtWidgetForMarkingImage::slot_setSaveDirectoryForLabel(QString directory)
{
    saveDirektoryForLabel = directory;
}

void QtWidgetForMarkingImage::slot_delRect()
{
    markupObjects_[activMarkupObject_].position->Delete();
    markupObjects_.erase(markupObjects_.begin() + activMarkupObject_);
    ui.widgetForImage->deleteFigure(activMarkupObject_);

    if (activMarkupObject_ == markupObjects_.size() && activMarkupObject_ > 0)
    {
        --activMarkupObject_;
        ui.widgetForImage->setActivFigure(activMarkupObject_);
    }
   
    if (markupObjects_.size() == 0)
    {
        ui.PB_deleteRectangel->setDisabled(true);
        activMarkupObject_ = -1;
        ui.cb_classes->setCurrentIndex(0);
    }

    if (activMarkupObject_ >= 0)
    {
        ui.cb_classes->setCurrentIndex(markupObjects_[activMarkupObject_].getClass());
        ui.cb_types->setCurrentIndex(markupObjects_[activMarkupObject_].getType());
    }
    ui.widgetForImage->updateImage();
}

void QtWidgetForMarkingImage::slot_changeClassLabel()
{
    if (activMarkupObject_ != -1 && !isUpdateFrame)
    {
        markupObjects_[activMarkupObject_].setClass(ui.cb_classes->currentIndex());
        markupObjects_[activMarkupObject_].setType(0);
        ui.widgetForImage->updateImage();
    }
}

void QtWidgetForMarkingImage::slot_changeImageSize()
{
    resizeActivImage();
}

void QtWidgetForMarkingImage::slot_setActivMarkupObject(int const index)
{
    if (index < markupObjects_.size())
    {
        markupObjects_[activMarkupObject_].setActiv(false);
        activMarkupObject_ = index;
        ui.widgetForImage->setActivFigure(index);
        ui.cb_classes->setCurrentIndex(markupObjects_[index].getClass());
        ui.cb_types->setCurrentIndex(markupObjects_[index].getType());
        markupObjects_[activMarkupObject_].setActiv(true);
        ui.widgetForImage->updateImage();
    }
}

void QtWidgetForMarkingImage::slot_changeTypes(const QString& className)
{
    ui.cb_types->clear();
    for (size_t i{}; i < typeClasses[className.toLocal8Bit().toStdString()].size(); ++i)
    {
        ui.cb_types->addItem(QString::fromUtf8(typeClasses[className.toLocal8Bit().toStdString()][i].c_str()));
    }
}

void QtWidgetForMarkingImage::slot_changeTypeLabel()
{
    if (activMarkupObject_ != -1 && !isUpdateFrame)
    {
        markupObjects_[activMarkupObject_].setType(ui.cb_types->currentIndex());
    }
}

void QtWidgetForMarkingImage::slot_updateScale(float newScale)
{
    activPenScale = newScale;
    for (auto &obj : markupObjects_)
    {
        obj.setPenScale(activPenScale);
    }
}

void QtWidgetForMarkingImage::slot_updateInputType()
{
    WorkMode oldMode{ activWorkMode };
    if (ui.rb_imageMode->isChecked())
    {
        activWorkMode = WorkMode::IMAGE;
        ui.widgetVideoTimeline->hide();
        ui.cb_useTraking->hide();
        ui.cb_leaveMarkup->hide();
        ui.pb_autoMapping->hide();
        autoMapping = false;
    }
    else if (ui.rb_videoMode->isChecked())
    {
        activWorkMode = WorkMode::VIDEO;
        ui.widgetVideoTimeline->show();
        ui.cb_useTraking->show();
        ui.cb_leaveMarkup->show();
        ui.pb_autoMapping->show();
        ui.pb_autoMapping->setStyleSheet("");

    }
    if (activWorkMode != oldMode)
    {
        clearFileList();
        ui.widgetForImage->clearDisplay();
    }
}

void QtWidgetForMarkingImage::slot_setActivFrame()
{
    updateVideoFrame();
}

void QtWidgetForMarkingImage::slot_enableDisableAutoMapping()
{
    autoMapping = !autoMapping;

    if (autoMapping)
        ui.pb_autoMapping->setStyleSheet("font-weight: bold;");
    else
        ui.pb_autoMapping->setStyleSheet("");
}
