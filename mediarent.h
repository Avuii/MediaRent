#ifndef MEDIARENT_H
#define MEDIARENT_H

#include <QMainWindow>
#include <QSqlDatabase>

class QColor;
class QResizeEvent;
class QTableWidget;
class QVariant;
class QString;

QT_BEGIN_NAMESPACE
namespace Ui {
class MediaRent;
}
QT_END_NAMESPACE

class MediaRent : public QMainWindow
{
    Q_OBJECT

public:
    explicit MediaRent(QWidget *parent = nullptr);
    ~MediaRent() override;

protected:
    void resizeEvent(QResizeEvent *event) override;

private:
    Ui::MediaRent *ui;
    QSqlDatabase db;

    bool isLoadingData = false;

    int selectedUserId = -1;
    int selectedItemId = -1;
    int selectedItemAvailable = 0;

    void setupScrollArea();
    void updateScrollAreaGeometry();
    void setupTables();
    void setupConnections();
    void configureTableColumns();

    bool connectToDatabase();

    void loadAllData();
    void loadUsers();
    void loadItems();
    void loadRentals();

    void addUser();
    void saveUserRow(int row);
    void editUser(int userId);
    void deleteUser(int userId);

    void addItem();
    void saveItemRow(int row);
    void editItem(int itemId);
    void deleteItem(int itemId);

    void updateUserCell(int row, int column);
    void updateItemCell(int row, int column);

    bool emailExists(const QString &email, int ignoredUserId = -1);
    bool itemExists(const QString &title, const QString &creator, int ignoredItemId = -1);

    void clearSelection();
    void updateRentButtonState();

    void rentSelectedItem();
    void returnRental(int rentalId);
    void extendRental(int rentalId);

    void exportRentalsToCsv();
    void applySearchFilter(const QString &text);

    void setTableItem(QTableWidget *table, int row, int column, const QVariant &value);
    void markRow(QTableWidget *table, int row, const QColor &color, const QString &tooltip);
};

#endif // MEDIARENT_H