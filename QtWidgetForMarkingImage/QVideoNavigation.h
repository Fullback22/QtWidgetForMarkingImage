#pragma once
#include <opencv2/core/core.hpp>
#include <opencv2/highgui/highgui.hpp>
#include <opencv2/opencv.hpp>

#include <QWidget>
#include <qstyle.h>
#include <qstyleoption.h>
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
	int getActivFrameNumber();
	bool nextFrame();
	bool previousFrame();
private:
	Ui::QVideoNavigationClass ui;
	unsigned int quantityFrame{};
	unsigned int numberActivFrame{1};
	QIntValidator* frameValidator{};
	cv::Mat activFrame{};
	cv::VideoCapture videoStream{};
	bool moveTimeLine{ false };
	double moveCoefficient{};

	void setFrameToLabel();
	void setActivFrame();
	void resizeEvent(QResizeEvent* event);
private slots:
	void slot_changeFrame(const QString& text);
	void slot_moveTimeLine(const int number);

signals:
	void changeFrameNumber();
	
};

