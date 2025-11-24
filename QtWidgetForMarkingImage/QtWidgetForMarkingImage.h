#pragma once
#include <fstream>
#include <iostream>
#include <map>
#include <sstream>

#include <opencv2/video/tracking.hpp>

#include <QtWidgets/QWidget>
#include "Display/QtGuiDisplay.h"
#include "MarkupObject.h"
#include "ui_QtWidgetForMarkingImage.h"

#include "QtWidgetsImageName.h"
#include "Classifier/Classifier.h"
#include"Loger/simplLoger.h"

class QtWidgetForMarkingImage : public QWidget
{
    enum class WorkMode
    {
        IMAGE = 0,
        VIDEO = 1
    };
    Q_OBJECT
    
    QtWidgetsImageName* filesNamesList{};
    int activFileId{};
    int quantityFiles{};
    Frame activImage_{};
    bool setCustomSize{};
    bool setCustomName{};
    float activPenScale{ 1.0 };
    bool isUpdateFrame{ true };
    bool autoMapping{ false };
    WorkMode activWorkMode{ WorkMode::IMAGE };

    QString saveDirektoryForImage{};
    QString saveDirektoryForLabel{};
    int sequenceIterator{ 0 };
    std::vector<MarkupObject> markupObjects_;
    int activMarkupObject_{ -1 };

    Classifier classLabels{};
    std::map<std::string, Classifier> typeClasses;

public:
    QtWidgetForMarkingImage(QWidget *parent = Q_NULLPTR);
    ~QtWidgetForMarkingImage();

private:
    Ui::QtWidgetForMarkingImageClass ui;
    void initScrollArea_withFileNames(QStringList& const fileNames);
    QString fileNameForMarkingImage(const QString pathName);
    QString fileNameForMarkingVideo(const QString pathName, const int frameNumber);
    void setActivFile(int const newActivFileId);
    cv::Mat getFirstFrame(const QString videoName);
    void resizeActivImage();
    void saveMarking();
    QString setSaveNameForImage();
    QString setSaveNameForLabel(const QString& imageName);
    QString getTempName(const QString& mainName);
    void loadClassifirs();
    void loadMarking(const QString& fileName);
    void parsLineToOjectParams(const std::string& line, MarkupObject& object);
    void convertBboxToAbsluteCoordinate(cv::Rect2f& inputRect, const cv::Size2i imageSize);
    void clearFileList();
    void chooseProcessedImages();
    void chooseProcessedVideos();
    void updateVideoFrame();
    
    void tracking(const cv::Mat& initImage, const cv::Mat& targetImage, MarkupObject& activObject);

public slots:
    void slot_chooseProcessedFiles();
    void slot_previousImage();
    void slot_nextImage();
    void slot_changeSizeRB();
    void slot_changeSaveNameRB();
    void slot_activateImage(int i);
    void slot_addMarkupObject();
    void slot_delRect();
    void slot_changeClassLabel();
    void slot_markingAndSaveImage();
    void slot_setSaveDirectoryForImage(QString directory);
    void slot_setSaveDirectoryForLabel(QString directory);
    void slot_chooseSaveDirectoryForImage();
    void slot_chooseSaveDirectoryForLabel();
    void slot_changeStartIterator(QString start);
    void slot_changeImageSize();
    void slot_setActivMarkupObject(int const index);
    void slot_changeTypes(const QString& className);
    void slot_changeTypeLabel();
    void slot_updateScale(float newScale);
    void slot_updateInputType();
    void slot_setActivFrame();
    void slot_enableDisableAutoMapping();
};