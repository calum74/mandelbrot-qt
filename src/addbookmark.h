#ifndef ADDBOOKMARK_H
#define ADDBOOKMARK_H

#include <QDialog>

namespace Ui {
class AddBookmark;
}

// Asks for the name of a new bookmark
class AddBookmark : public QDialog
{
    Q_OBJECT

public:
    explicit AddBookmark(QWidget *parent = nullptr);
    ~AddBookmark();
    // Can contain '/' to put the bookmark in a submenu
    QString getName() const;

  private:
    Ui::AddBookmark *ui;
};

#endif // ADDBOOKMARK_H
