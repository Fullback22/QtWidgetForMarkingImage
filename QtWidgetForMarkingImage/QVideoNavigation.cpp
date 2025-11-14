#include "QVideoNavigation.h"

QVideoNavigation::QVideoNavigation(QWidget* parent)
	: QWidget(parent),
	frameValidator{ new QIntValidator{this} }
{
	ui.setupUi(this);

	

	connect(ui.timeLine, &QScrollBar::valueChanged, this, &QVideoNavigation::slot_moveTimeLine);
	connect(ui.le_frameNumber, &QLineEdit::textChanged, this, &QVideoNavigation::slot_changeFrame);

}

QVideoNavigation::~QVideoNavigation()
{

}

void QVideoNavigation::setVideo(const QString& fileName)
{
	videoStream.open(fileName.toUtf8().toStdString());
	if (!videoStream.isOpened())
	{
		throw QString("Failed to load video: " + fileName);
	}

	quantityFrame = videoStream.get(cv::CAP_PROP_FRAME_COUNT);
	frameValidator->setBottom(0);
	frameValidator->setTop(quantityFrame - 1);
	ui.le_frameNumber->setValidator(frameValidator);

	ui.timeLine->setMaximum(quantityFrame - 1);
	ui.timeLine->update();

	moveCoefficient = static_cast<double>(ui.timeLine->size().width() - ui.labe_activFrame->width()) / (quantityFrame - 1);
	ui.le_frameNumber->setText(QString::number(0));
}

cv::Mat QVideoNavigation::getActivFrame()
{
	return activFrame;
}

int QVideoNavigation::getActivFrameNumber()
{
	return numberActivFrame;
}

bool QVideoNavigation::nextFrame()
{
	if (numberActivFrame + 1 < quantityFrame)
	{
		ui.le_frameNumber->setText(QString::number(numberActivFrame + 1));
		return true;
	}
	return false;
}

bool QVideoNavigation::previuFrame()
{
	if (numberActivFrame > 0)
	{
		ui.le_frameNumber->setText(QString::number(numberActivFrame - 1));
		return true;
	}
	return false;
}

void QVideoNavigation::setFrameToLabel()
{
	cv::Size labelSize{ ui.labe_activFrame->minimumWidth(), ui.labe_activFrame->minimumHeight() };
	cv::Mat toLabel{};
	cv::resize(activFrame, toLabel, labelSize);
	ui.labe_activFrame->setPixmap(QPixmap::fromImage(QImage(toLabel.data, toLabel.cols, toLabel.rows, toLabel.step, QImage::Format_BGR888)));
}

void QVideoNavigation::setActivFrame()
{
	if (videoStream.isOpened())
	{
		videoStream.set(cv::CAP_PROP_POS_FRAMES, numberActivFrame);
		cv::Mat buferFrame{};
		videoStream >> buferFrame;
		if (!buferFrame.empty())
		{
			activFrame = buferFrame;
			emit changeFrameNumber();
		}
			
	}
}

void QVideoNavigation::resizeEvent(QResizeEvent* event)
{
	moveCoefficient = static_cast<double>(ui.timeLine->size().width() - ui.labe_activFrame->width()) / (quantityFrame - 1);
	ui.labe_activFrame->move(numberActivFrame * moveCoefficient, 0);
}

void QVideoNavigation::slot_moveTimeLine(const int number)
{
	moveTimeLine = true;
	ui.le_frameNumber->setText(QString::number(number));
}

void QVideoNavigation::slot_changeFrame(const QString& text)
{
	unsigned int newFrameNumber{ static_cast<unsigned int>(text.toInt()) };
	if (newFrameNumber > quantityFrame)
	{
		ui.le_frameNumber->setText(QString::number(numberActivFrame));
	}
	else if (newFrameNumber != numberActivFrame)
	{
		numberActivFrame = newFrameNumber;
		setActivFrame();
		setFrameToLabel();
		ui.le_frameNumber->setText(QString::number(numberActivFrame));
		if (!moveTimeLine)
		{
			ui.timeLine->setSliderPosition(numberActivFrame);
		}
		moveTimeLine = false;
		ui.labe_activFrame->move(numberActivFrame* moveCoefficient, 0);
	}
	else
	{
		
	}
}

