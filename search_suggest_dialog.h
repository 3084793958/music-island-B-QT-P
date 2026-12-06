#ifndef SEARCH_SUGGEST_DIALOG_H
#define SEARCH_SUGGEST_DIALOG_H

#include <QDialog>
#include <QTimer>
#include <QString>

class QPaintEvent;

class No_Style_ComboBox;
class QNetwork_Loader_Interface;
class MusicPlatform;

class Search_Suggest_Dialog : public QDialog
{
    Q_OBJECT
public:
    explicit Search_Suggest_Dialog(QWidget *parent = nullptr);
    ~Search_Suggest_Dialog() override;
    void setKeyword(const QString &keyword);
signals:
    void searchConfirmed(const QString &keyword);
protected:
    void changeEvent(QEvent *event) override;
    void paintEvent(QPaintEvent *event) override;
private slots:
    void onTextChanged(const QString &text);
    void onSuggestTimeout();
    void onActivated(int index);
    void refreshDynamicText();
private:
    void requestSuggest(const QString &keyword);
    QNetwork_Loader_Interface *netLoader();
    MusicPlatform *currentPlatform();
    No_Style_ComboBox *m_combo = nullptr;
    QTimer *m_suggestTimer = nullptr;
    QString m_lastKeyword;
    bool m_searchedOnce = false;
};

#endif // SEARCH_SUGGEST_DIALOG_H