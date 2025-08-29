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
	videoStream.open(fileName.toLocal8Bit().toStdString());
	if (!videoStream.isOpened())
	{
		throw QString("Failed to load video: " + fileName);
	}

	quantityFrame = videoStream.get(cv::CAP_PROP_FRAME_COUNT);
	frameValidator->setBottom(0);
	frameValidator->setTop(quantityFrame);
	ui.le_frameNumber->setValidator(frameValidator);

	ui.timeLine->setMaximum(quantityFrame);

	ui.le_frameNumber->setText(QString::number(0));


	numberActivFrame = 0;
	setActivFrame();
	setFrameToLabel();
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
		videoStream >> activFrame;
		emit changeFrameNumber(numberActivFrame);
	}
}

void QVideoNavigation::slot_moveTimeLine(const int number)
{
	ui.le_frameNumber->setText(QString::number(number));
}

void QVideoNavigation::slot_changeFrame(const int number)
{
	numberActivFrame = number;
	setActivFrame();
	setFrameToLabel();
}

