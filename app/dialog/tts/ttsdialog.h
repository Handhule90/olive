#ifndef TTSDIALOG_H
#define TTSDIALOG_H

#include <QComboBox>
#include <QDialog>
#include <QPlainTextEdit>
#include <QSlider>

#include "ttsengine.h"

namespace olive {

class TTSDialog : public QDialog
{
  Q_OBJECT
public:
  TTSDialog(QWidget *parent = nullptr);

private slots:
  void Preview();
  void AddToTimeline();

private:
  TTSEngine engine_;
  QPlainTextEdit *text_;
  QComboBox *voice_;
  QSlider *rate_;
  QSlider *volume_;

};

}

#endif // TTSDIALOG_H
