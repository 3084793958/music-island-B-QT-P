#ifndef TRANS_SETTINGS_DIALOG_H
#define TRANS_SETTINGS_DIALOG_H

#include <QDialog>
#include <QListWidget>
#include <QPushButton>
#include <QLabel>

class QDragEnterEvent;
class QDropEvent;

class Trans_Settings_Dialog : public QDialog
{
    Q_OBJECT
public:
    static void showDialog(QWidget *parent = nullptr);
protected:
    void dragEnterEvent(QDragEnterEvent *event) override;
    void dropEvent(QDropEvent *event) override;
private:
    explicit Trans_Settings_Dialog(QWidget *parent = nullptr);
    void initUI();
    void refreshList();
    void addFileToList(const QString &path);
    void onBrowseClicked();
    void onRemoveClicked();
    void onApplyClicked();
    void refreshDynamicText();

    QLabel *m_titleLabel = nullptr;
    QListWidget *m_listWidget = nullptr;
    QPushButton *m_browseBtn = nullptr;
    QPushButton *m_removeBtn = nullptr;
    QPushButton *m_applyBtn = nullptr;
    QPushButton *m_closeBtn = nullptr;
};

#endif // TRANS_SETTINGS_DIALOG_H
