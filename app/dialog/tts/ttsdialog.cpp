#include "ttsdialog.h"

#include <QDateTime>
#include <QDir>
#include <QFileInfo>
#include <QFormLayout>
#include <QMessageBox>
#include <QPushButton>
#include <QStandardPaths>

#include "core.h"
#include "node/project/footage/footage.h"
#include "panel/panelmanager.h"
#include "panel/timeline/timeline.h"
#include "task/project/import/import.h"

namespace olive {

TTSDialog::TTSDialog(QWidget *parent) :
  QDialog(parent)
{
  setWindowTitle(tr("Text to Speech"));
  resize(420, 300);

  QFormLayout *layout = new QFormLayout(this);

  text_ = new QPlainTextEdit();
  layout->addRow(text_);

  voice_ = new QComboBox();
  for (const TTSEngine::Voice &v : TTSEngine::Voices()) {
    voice_->addItem(QString::fromStdWString(v.name), QString::fromStdWString(v.id));
  }
  layout->addRow(tr("Voice"), voice_);

  rate_ = new QSlider(Qt::Horizontal);
  rate_->setRange(-10, 10);
  layout->addRow(tr("Speed"), rate_);

  volume_ = new QSlider(Qt::Horizontal);
  volume_->setRange(0, 100);
  volume_->setValue(100);
  layout->addRow(tr("Volume"), volume_);

  QPushButton *preview = new QPushButton(tr("Preview"));
  connect(preview, &QPushButton::clicked, this, &TTSDialog::Preview);
  layout->addRow(preview);

  QPushButton *add = new QPushButton(tr("Add to Timeline"));
  connect(add, &QPushButton::clicked, this, &TTSDialog::AddToTimeline);
  layout->addRow(add);
}

void TTSDialog::Preview()
{
  if (!engine_.Preview(text_->toPlainText().toStdWString(), voice_->currentData().toString().toStdWString(),
                       rate_->value(), volume_->value())) {
    QMessageBox::warning(this, windowTitle(), tr("Could not speak with this voice."));
  }
}

void TTSDialog::AddToTimeline()
{
  QString text = text_->toPlainText().trimmed();
  if (text.isEmpty() || voice_->currentIndex() < 0) {
    QMessageBox::warning(this, windowTitle(), tr("Enter some text and choose a voice."));
    return;
  }

  Project *project = Core::instance()->GetActiveProject();
  TimelinePanel *panel = PanelManager::instance()->MostRecentlyFocused<TimelinePanel>();
  if (!project || !panel || !panel->timeline_widget()->sequence()) {
    QMessageBox::warning(this, windowTitle(), tr("Open a sequence first."));
    return;
  }

  // Beside the project if saved, otherwise in Documents
  QString base = project->filename().isEmpty()
      ? QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation)
      : QFileInfo(project->filename()).absolutePath();
  QDir dir(QDir(base).filePath(QStringLiteral("TTS")));
  if (!dir.mkpath(QStringLiteral("."))) {
    QMessageBox::critical(this, windowTitle(), tr("Could not create the TTS folder."));
    return;
  }

  QString path = dir.filePath(QStringLiteral("tts_%1.wav").arg(
      QDateTime::currentDateTime().toString(QStringLiteral("yyyyMMdd_HHmmss_zzz"))));

  engine_.Stop();
  if (!engine_.SaveWav(text.toStdWString(), voice_->currentData().toString().toStdWString(),
                       rate_->value(), volume_->value(), QDir::toNativeSeparators(path).toStdWString())) {
    QMessageBox::critical(this, windowTitle(), tr("Speech generation failed."));
    return;
  }

  ProjectImportTask import(Core::instance()->GetSelectedFolderInActiveProject(), {path});
  if (!import.Start() || import.GetImportedFootage().isEmpty()) {
    QMessageBox::critical(this, windowTitle(), tr("Could not import the audio file."));
    return;
  }

  Core::instance()->undo_stack()->push(import.GetCommand(), tr("Import Speech"));
  panel->timeline_widget()->PlaceAudioOnFreeTrack(import.GetImportedFootage().first());

  accept();
}

}
