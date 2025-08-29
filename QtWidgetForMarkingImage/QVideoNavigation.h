#pragma once
#include <opencv2/core/core.hpp>
#include <opencv2/highgui/highgui.hpp>
#include <opencv2/opencv.hpp>

#include <QWidget>
#include <qvalidator.h>
#include "ui_QVideoNavigation.h"

class QVideoNavigation : public QWidget
{
	Q_OBJECT

public:
	QVideoNavigation(QWidget *parent = nullptr);
	~QVideoNavigation();
	
	void setVideo(const QString& fileName);
	cv::Mat getActivFrame();
private:
	Ui::QVideoNavigationClass ui;
	unsigned int quantityFrame{};
	unsigned int numberActivFrame{};
	QIntValidator* frameValidator{};
	cv::Mat activFrame{};
	cv::VideoCapture videoStream{};

	void setFrameToLabel();
	void setActivFrame();
private slots:
	void slot_changeFrame(const int number);
	void slot_moveTimeLine(const int number);

signals:
	void changeFrameNumber();
	
};

