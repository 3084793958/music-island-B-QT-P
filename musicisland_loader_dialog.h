#ifndef MUSICISLAND_LOADER_DIALOG_H
#define MUSICISLAND_LOADER_DIALOG_H
#include <QDialog>
#include <QList>
class QLabel;
class QLineEdit;
class QSpinBox;
class MusicIsland_Loader_Dialog : public QDialog
{
    Q_OBJECT
public:
    static bool showDialog(QWidget *parent = nullptr);
private:
    explicit MusicIsland_Loader_Dialog(QWidget *parent = nullptr);
    void initUI();
    void loadFromSettings();
    void saveToSettings();
    void onAccepted();
    struct PathRow
    {
        QString key;
        QString *ptr;
        QLabel *label;
        QLineEdit *edit;
    };
    struct SizeRow
    {
        QString key;
        size_t *ptr;
        QLabel *label;
        QSpinBox *spin;
    };
    QList<PathRow> m_pathRows;
    QList<SizeRow> m_sizeRows;
};
#endif
