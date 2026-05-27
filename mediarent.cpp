#include "mediarent.h"
#include "ui_mediarent.h"

#include <QVector>
#include <QAbstractItemView>
#include <QBrush>
#include <QColor>
#include <QFile>
#include <QFileDialog>
#include <QHeaderView>
#include <QHBoxLayout>
#include <QIcon>
#include <QInputDialog>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QRegularExpression>
#include <QResizeEvent>
#include <QSize>
#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>
#include <QStyle>
#include <QStringList>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QTextStream>
#include <QVariant>
#include <QDebug>
#include <QFile>

static QString normalizedText(const QString &value)
{
    return value.trimmed().simplified();
}

static bool isValidEmail(const QString &email)
{
    if (email.trimmed().isEmpty())
        return true;

    static const QRegularExpression emailRegex(
        R"(^[A-Z0-9._%+\-]+@[A-Z0-9.\-]+\.[A-Z]{2,}$)",
        QRegularExpression::CaseInsensitiveOption
        );

    return emailRegex.match(email.trimmed()).hasMatch();
}

static QString normalizeItemType(const QString &rawType)
{
    QString type = normalizedText(rawType).toLower();

    if (type == "gra")
        return "Gra";

    if (type == "książka" || type == "ksiazka")
        return "Książka";

    return "";
}

static QString availabilityText(int availableCount)
{
    if (availableCount <= 0)
        return "Brak dostępnych";

    return QString::number(availableCount);
}

static const QColor redRowColor(90, 31, 42);
static const QColor yellowRowColor(90, 66, 31);
static const QColor greenRowColor(23, 53, 47);
static const QColor lightTextColor(243, 244, 246);


static QIcon appIcon(const QString &fileName)
{
    return QIcon(":/icons/" + fileName);
}

static void setColumnsToFill(QTableWidget *table, const QVector<int> &columns, const QVector<int> &weights)
{
    if (!table || columns.size() != weights.size() || columns.isEmpty())
        return;

    QHeaderView *header = table->horizontalHeader();

    header->setSectionResizeMode(QHeaderView::Interactive);
    header->setMinimumSectionSize(60);
    header->setStretchLastSection(false);

    table->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);

    int availableWidth = table->viewport()->width() - 4;

    if (availableWidth <= 0)
        availableWidth = table->width() - 4;

    int totalWeight = 0;

    for (int weight : weights)
        totalWeight += weight;

    if (totalWeight <= 0)
        return;

    int usedWidth = 0;

    for (int i = 0; i < columns.size(); ++i)
    {
        int column = columns[i];

        if (i == columns.size() - 1)
        {
            int lastWidth = availableWidth - usedWidth;

            if (lastWidth < header->minimumSectionSize())
                lastWidth = header->minimumSectionSize();

            table->setColumnWidth(column, lastWidth);
        }
        else
        {
            int width = availableWidth * weights[i] / totalWeight;

            if (width < header->minimumSectionSize())
                width = header->minimumSectionSize();

            table->setColumnWidth(column, width);
            usedWidth += width;
        }
    }
}

static QString actionButtonStyle()
{
    return R"(
        QPushButton {
            background-color: #272B36;
            color: #E5E7EB;
            border: 1px solid #3B4252;
            border-radius: 8px;
            padding: 4px 8px;
            font-size: 9pt;
            min-height: 26px;
        }

        QPushButton:hover {
            background-color: #303644;
            border: 1px solid #10A37F;
        }

        QPushButton:pressed {
            background-color: #111827;
        }
    )";
}

static QString saveButtonStyle()
{
    return R"(
        QPushButton {
            background-color: #17352F;
            color: #A7F3D0;
            border: 1px solid #10A37F;
            border-radius: 8px;
            padding: 4px 8px;
            font-size: 9pt;
            min-height: 26px;
            font-weight: 700;
        }

        QPushButton:hover {
            background-color: #1D4A40;
            color: white;
        }

        QPushButton:pressed {
            background-color: #0E8F70;
            color: white;
        }
    )";
}

static QString dangerButtonStyle()
{
    return R"(
        QPushButton {
            background-color: #3A1F2A;
            color: #FCA5A5;
            border: 1px solid #7F1D1D;
            border-radius: 8px;
            padding: 4px 8px;
            font-size: 9pt;
            min-height: 26px;
        }

        QPushButton:hover {
            background-color: #4A2430;
            color: white;
        }

        QPushButton:pressed {
            background-color: #7F1D1D;
        }
    )";
}

MediaRent::MediaRent(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MediaRent)
{
    ui->setupUi(this);
    qDebug() << "add exists:" << QFile(":/icons/add.png").exists();
    qDebug() << "refresh exists:" << QFile(":/icons/refresh.png").exists();
    qDebug() << "search exists:" << QFile(":/icons/search.png").exists();

    qDebug() << "add icon null:" << QIcon(":/icons/add.png").isNull();
    qDebug() << "refresh icon null:" << QIcon(":/icons/refresh.png").isNull();
    qDebug() << "search icon null:" << QIcon(":/icons/search.png").isNull();
    setupScrollArea();
    setupTables();
    setupConnections();

    ui->Wyszukiwarka->clear();
    ui->Wyszukiwarka->setPlaceholderText("Szukaj użytkownika lub tytułu...");
    ui->Wyszukiwarka->addAction(
        QIcon(":/icons/search.png"),
        QLineEdit::LeadingPosition
        );

    ui->Odswiez->setText("Odśwież");
    ui->Odswiez->setIcon(QIcon(":/icons/refresh.png"));
    ui->Odswiez->setIconSize(QSize(16, 16));

    ui->Eksportuj->setText("Eksportuj");
    ui->Eksportuj->setIcon(QIcon(":/icons/export.png"));
    ui->Eksportuj->setIconSize(QSize(16, 16));

    ui->DodajUzytkownika->setText("Dodaj użytkownika");
    ui->DodajUzytkownika->setIcon(QIcon(":/icons/add-user.png"));
    ui->DodajUzytkownika->setIconSize(QSize(16, 16));

    ui->DodajPozycje->setText("Dodaj pozycję");
    ui->DodajPozycje->setIcon(QIcon(":/icons/add.png"));
    ui->DodajPozycje->setIconSize(QSize(16, 16));

    ui->Wypozycz->setText("Wypożycz");
    ui->Wypozycz->setIcon(QIcon(":/icons/rent.png"));
    ui->Wypozycz->setIconSize(QSize(16, 16));

    ui->WyczyscWybor->setText("Wyczyść wybór");
    ui->WyczyscWybor->setIcon(QIcon(":/icons/cancel.png"));
    ui->WyczyscWybor->setIconSize(QSize(16, 16));

    if (connectToDatabase())
    {
        loadAllData();

        statusBar()->showMessage(
            "Połączono z bazą danych MediaRentDb. Aktywne wypożyczenia: "
            + QString::number(ui->tabelaaktualnewypoczyczenia->rowCount())
            );
    }
    else
    {
        statusBar()->showMessage("Brak połączenia z bazą danych.");
    }
}

MediaRent::~MediaRent()
{
    if (db.isOpen())
        db.close();

    delete ui;
}

void MediaRent::setupScrollArea()
{
    resize(950, 720);
    setMinimumSize(950, 600);

    ui->scrollArea->setWidgetResizable(false);
    ui->scrollArea->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    ui->scrollArea->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);

    updateScrollAreaGeometry();
}


void MediaRent::updateScrollAreaGeometry()
{
    const int margin = 24;
    const int topBarY = 30;
    const int topBarHeight = 38;
    const int gap = 12;

    ui->MediaRentLabel->setGeometry(margin, topBarY, 190, topBarHeight);

    const int buttonWidth = 140;
    const int buttonHeight = 38;

    const int exportX = width() - margin - buttonWidth;
    const int refreshX = exportX - gap - buttonWidth;

    ui->Eksportuj->setGeometry(exportX, topBarY, buttonWidth, buttonHeight);
    ui->Odswiez->setGeometry(refreshX, topBarY, buttonWidth, buttonHeight);

    const int searchX = 220;
    int searchWidth = refreshX - gap - searchX;

    if (searchWidth < 320)
        searchWidth = 320;

    ui->Wyszukiwarka->setGeometry(searchX, topBarY, searchWidth, buttonHeight);

    const int scrollTop = 88;
    const int bottomMargin = 20;

    ui->scrollArea->setGeometry(
        margin,
        scrollTop,
        width() - 2 * margin,
        height() - scrollTop - bottomMargin
        );

    int contentWidth = ui->scrollArea->viewport()->width();

    if (contentWidth < 900)
        contentWidth = 900;

    const int contentHeight = 1540;

    ui->scrollAreaWidgetContents->setMinimumSize(contentWidth, contentHeight);
    ui->scrollAreaWidgetContents->resize(contentWidth, contentHeight);

    const int cardX = 20;
    int cardWidth = contentWidth - 2 * cardX;

    if (cardWidth < 860)
        cardWidth = 860;

    // NOWE WYPOŻYCZENIE

    ui->Wypozyczanie->setGeometry(cardX, 20, cardWidth, 360);

    const int innerGap = 12;
    const int rentInnerWidth = cardWidth - 20;
    const int rentColumnWidth = (rentInnerWidth - innerGap) / 2;

    ui->Uzytkownik->setGeometry(10, 40, rentColumnWidth, 250);
    ui->Pozycja->setGeometry(10 + rentColumnWidth + innerGap, 40, rentColumnWidth, 250);

    ui->tabelaUzytkownik->setGeometry(10, 30, rentColumnWidth - 20, 211);
    ui->tabelaPozycja->setGeometry(10, 30, rentColumnWidth - 20, 211);

    const int rentButtonWidth = 160;
    const int clearButtonWidth = 170;
    const int buttonsWidth = rentButtonWidth + gap + clearButtonWidth;
    const int buttonsX = (cardWidth - buttonsWidth) / 2;

    ui->Wypozycz->setGeometry(buttonsX, 300, rentButtonWidth, 41);
    ui->WyczyscWybor->setGeometry(buttonsX + rentButtonWidth + gap, 300, clearButtonWidth, 41);

    // AKTUALNE WYPOŻYCZENIA

    ui->AktualneWypozyczenia->setGeometry(cardX, 410, cardWidth, 320);
    ui->tabelaaktualnewypoczyczenia->setGeometry(20, 40, cardWidth - 40, 270);

    // PANEL ZARZĄDZANIA — JEDNA TABELA POD DRUGĄ

    ui->Panelzarzadzania->setGeometry(cardX, 760, cardWidth, 760);

    const int panelInnerWidth = cardWidth - 20;

    ui->Uzytkownicy->setGeometry(10, 50, panelInnerWidth, 310);
    ui->tabelaUzytkownik_2->setGeometry(10, 30, panelInnerWidth - 20, 211);

    const int addUserButtonWidth = 230;

    ui->DodajUzytkownika->setGeometry(
        (panelInnerWidth - addUserButtonWidth) / 2,
        250,
        addUserButtonWidth,
        41
        );

    ui->Pozycje->setGeometry(10, 400, panelInnerWidth, 330);
    ui->tabelaPozycja_2->setGeometry(10, 30, panelInnerWidth - 20, 220);

    const int addItemButtonWidth = 220;

    ui->DodajPozycje->setGeometry(
        (panelInnerWidth - addItemButtonWidth) / 2,
        260,
        addItemButtonWidth,
        41
        );

    configureTableColumns();
}

void MediaRent::resizeEvent(QResizeEvent *event)
{
    QMainWindow::resizeEvent(event);

    if (ui && ui->scrollArea && ui->scrollAreaWidgetContents)
        updateScrollAreaGeometry();
}

void MediaRent::setupTables()
{
    QList<QTableWidget*> tables = {
        ui->tabelaUzytkownik,
        ui->tabelaPozycja,
        ui->tabelaaktualnewypoczyczenia,
        ui->tabelaUzytkownik_2,
        ui->tabelaPozycja_2
    };

    for (QTableWidget *table : tables)
    {
        table->setSelectionBehavior(QAbstractItemView::SelectRows);
        table->setSelectionMode(QAbstractItemView::SingleSelection);
        table->setAlternatingRowColors(true);

        table->verticalHeader()->setVisible(false);
        table->verticalHeader()->setDefaultSectionSize(56);
        table->verticalHeader()->setMinimumSectionSize(56);

        table->horizontalHeader()->setSectionResizeMode(QHeaderView::Interactive);
        table->horizontalHeader()->setMinimumSectionSize(70);
        table->horizontalHeader()->setStretchLastSection(false);

        table->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
        table->setShowGrid(false);
        table->setWordWrap(false);
    }

    // Tabele wyboru: można zaznaczyć wiersz, ale nie ma edycji ani brzydkiego focusa komórki.
    ui->tabelaUzytkownik->setEditTriggers(QAbstractItemView::NoEditTriggers);
    ui->tabelaPozycja->setEditTriggers(QAbstractItemView::NoEditTriggers);

    ui->tabelaUzytkownik->setFocusPolicy(Qt::NoFocus);
    ui->tabelaPozycja->setFocusPolicy(Qt::NoFocus);

    // Aktualne wypożyczenia: bez edycji, bez focusa komórki.
    ui->tabelaaktualnewypoczyczenia->setEditTriggers(QAbstractItemView::NoEditTriggers);
    ui->tabelaaktualnewypoczyczenia->setFocusPolicy(Qt::NoFocus);

    // Panel zarządzania: tutaj zostawiamy edycję komórek.
    ui->tabelaUzytkownik_2->setEditTriggers(
        QAbstractItemView::DoubleClicked |
        QAbstractItemView::EditKeyPressed
        );

    ui->tabelaPozycja_2->setEditTriggers(
        QAbstractItemView::DoubleClicked |
        QAbstractItemView::EditKeyPressed
        );

    ui->tabelaUzytkownik_2->setFocusPolicy(Qt::StrongFocus);
    ui->tabelaPozycja_2->setFocusPolicy(Qt::StrongFocus);

    ui->Wypozycz->setEnabled(false);

    configureTableColumns();
}

void MediaRent::configureTableColumns()
{
    auto prepareTable = [](QTableWidget *table)
    {
        if (!table)
            return;

        QHeaderView *header = table->horizontalHeader();

        header->setSectionResizeMode(QHeaderView::Interactive);
        header->setMinimumSectionSize(60);
        header->setStretchLastSection(false);

        table->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    };

    prepareTable(ui->tabelaUzytkownik);
    prepareTable(ui->tabelaPozycja);
    prepareTable(ui->tabelaaktualnewypoczyczenia);
    prepareTable(ui->tabelaUzytkownik_2);
    prepareTable(ui->tabelaPozycja_2);

    // Tabela wyboru użytkownika: ID ukryte, widoczne są 1-4.
    if (ui->tabelaUzytkownik->columnCount() >= 5)
    {
        setColumnsToFill(
            ui->tabelaUzytkownik,
            {1, 2, 3, 4},
            {18, 22, 42, 18}
            );
    }

    // Tabela wyboru pozycji: ID ukryte, widoczne są 1-6.
    if (ui->tabelaPozycja->columnCount() >= 7)
    {
        setColumnsToFill(
            ui->tabelaPozycja,
            {1, 2, 3, 4, 5, 6},
            {11, 28, 25, 11, 14, 11}
            );
    }

    // Aktualne wypożyczenia: ID ukryte, widoczne są 1-6.
    if (ui->tabelaaktualnewypoczyczenia->columnCount() >= 7)
    {
        setColumnsToFill(
            ui->tabelaaktualnewypoczyczenia,
            {1, 2, 3, 4, 5, 6},
            {16, 18, 15, 13, 13, 25}
            );
    }

    // Panel zarządzania — użytkownicy: ID ukryte, widoczne są 1-4.
    if (ui->tabelaUzytkownik_2->columnCount() >= 5)
    {
        setColumnsToFill(
            ui->tabelaUzytkownik_2,
            {1, 2, 3, 4},
            {17, 20, 38, 25}
            );
    }

    // Panel zarządzania — pozycje: ID ukryte, widoczne są 1-6.
    if (ui->tabelaPozycja_2->columnCount() >= 7)
    {
        setColumnsToFill(
            ui->tabelaPozycja_2,
            {1, 2, 3, 4, 5, 6},
            {10, 24, 22, 9, 15, 20}
            );
    }
}

void MediaRent::setupConnections()
{
    connect(ui->Odswiez, &QPushButton::clicked, this, [this]()
            {
                loadAllData();

                statusBar()->showMessage(
                    "Dane odświeżone. Aktywne wypożyczenia: "
                    + QString::number(ui->tabelaaktualnewypoczyczenia->rowCount())
                    );
            });

    connect(ui->Eksportuj, &QPushButton::clicked, this, &MediaRent::exportRentalsToCsv);

    connect(ui->DodajUzytkownika, &QPushButton::clicked, this, &MediaRent::addUser);
    connect(ui->DodajPozycje, &QPushButton::clicked, this, &MediaRent::addItem);

    connect(ui->WyczyscWybor, &QPushButton::clicked, this, &MediaRent::clearSelection);
    connect(ui->Wypozycz, &QPushButton::clicked, this, &MediaRent::rentSelectedItem);

    connect(ui->Wyszukiwarka, &QLineEdit::textChanged, this, &MediaRent::applySearchFilter);

    connect(ui->tabelaUzytkownik, &QTableWidget::itemSelectionChanged, this, [this]()
            {
                int row = ui->tabelaUzytkownik->currentRow();

                if (row < 0 || !ui->tabelaUzytkownik->item(row, 0))
                    return;

                selectedUserId = ui->tabelaUzytkownik->item(row, 0)->text().toInt();

                QString firstName = ui->tabelaUzytkownik->item(row, 1)->text();
                QString lastName = ui->tabelaUzytkownik->item(row, 2)->text();

                statusBar()->showMessage("Wybrano użytkownika: " + firstName + " " + lastName);

                updateRentButtonState();
            });

    connect(ui->tabelaPozycja, &QTableWidget::itemSelectionChanged, this, [this]()
            {
                int row = ui->tabelaPozycja->currentRow();

                if (row < 0 || !ui->tabelaPozycja->item(row, 0))
                    return;

                selectedItemId = ui->tabelaPozycja->item(row, 0)->text().toInt();

                QTableWidgetItem *availableItem = ui->tabelaPozycja->item(row, 5);
                selectedItemAvailable = availableItem ? availableItem->data(Qt::UserRole).toInt() : 0;

                QString title = ui->tabelaPozycja->item(row, 2)->text();

                if (selectedItemAvailable <= 0)
                {
                    statusBar()->showMessage(
                        "Wybrano pozycję: " + title + " | Brak dostępnych egzemplarzy."
                        );
                }
                else
                {
                    statusBar()->showMessage(
                        "Wybrano pozycję: " + title + " | Dostępne: "
                        + QString::number(selectedItemAvailable)
                        );
                }

                updateRentButtonState();
            });
}

bool MediaRent::connectToDatabase()
{
    if (!QSqlDatabase::isDriverAvailable("QODBC"))
    {
        QMessageBox::critical(
            this,
            "Brak QODBC",
            "Qt nie widzi sterownika QODBC.\n"
            "Sprawdź, czy w CMake dodano Qt::Sql."
            );

        return false;
    }

    db = QSqlDatabase::addDatabase("QODBC");

    QString connectionString =
        "DRIVER={ODBC Driver 18 for SQL Server};"
        "SERVER=.\\SQLEXPRESS01;"
        "DATABASE=MediaRentDb;"
        "Trusted_Connection=yes;"
        "Encrypt=yes;"
        "TrustServerCertificate=yes;"
        "Connection Timeout=5;";

    db.setDatabaseName(connectionString);

    if (!db.open())
    {
        QMessageBox::critical(
            this,
            "Błąd połączenia z bazą",
            "Nie udało się połączyć z bazą danych.\n\n" + db.lastError().text()
            );

        return false;
    }

    QSqlQuery testQuery(db);

    if (!testQuery.exec("SELECT COUNT(*) FROM dbo.AppUsers"))
    {
        QMessageBox::critical(
            this,
            "Błąd zapytania testowego",
            "Połączenie z bazą działa, ale zapytanie testowe się nie wykonało.\n\n"
                + testQuery.lastError().text()
            );

        return false;
    }

    return true;
}

void MediaRent::loadAllData()
{
    if (!db.isOpen())
        return;

    isLoadingData = true;

    loadUsers();
    loadItems();
    loadRentals();

    isLoadingData = false;

    clearSelection();
    applySearchFilter(ui->Wyszukiwarka->text());
    configureTableColumns();
}

void MediaRent::loadUsers()
{
    ui->tabelaUzytkownik->clear();
    ui->tabelaUzytkownik->setRowCount(0);
    ui->tabelaUzytkownik->setColumnCount(5);
    ui->tabelaUzytkownik->setHorizontalHeaderLabels({
        "ID", "Imię", "Nazwisko", "E-mail", "Aktywne"
    });

    ui->tabelaUzytkownik_2->clear();
    ui->tabelaUzytkownik_2->setRowCount(0);
    ui->tabelaUzytkownik_2->setColumnCount(5);
    ui->tabelaUzytkownik_2->setHorizontalHeaderLabels({
        "ID", "Imię", "Nazwisko", "E-mail", "Akcje"
    });

    QSqlQuery query(db);

    bool ok = query.exec(R"(
        SELECT
            u.Id,
            u.FirstName,
            u.LastName,
            u.Email,
            COUNT(r.Id) AS ActiveRentals
        FROM dbo.AppUsers u
        LEFT JOIN dbo.Rentals r
            ON r.UserId = u.Id
            AND r.ReturnDate IS NULL
        GROUP BY u.Id, u.FirstName, u.LastName, u.Email
        ORDER BY u.LastName, u.FirstName
    )");

    if (!ok)
    {
        QMessageBox::critical(this, "Błąd ładowania użytkowników", query.lastError().text());
        return;
    }

    int row = 0;

    while (query.next())
    {
        int userId = query.value(0).toInt();

        ui->tabelaUzytkownik->insertRow(row);
        setTableItem(ui->tabelaUzytkownik, row, 0, query.value(0));
        setTableItem(ui->tabelaUzytkownik, row, 1, query.value(1));
        setTableItem(ui->tabelaUzytkownik, row, 2, query.value(2));
        setTableItem(ui->tabelaUzytkownik, row, 3, query.value(3));
        int activeRentals = query.value(4).toInt();
        QString activeText = activeRentals > 0 ? "Tak" : "Nie";

        setTableItem(ui->tabelaUzytkownik, row, 4, activeText);

        if (ui->tabelaUzytkownik->item(row, 4))
        {
            ui->tabelaUzytkownik->item(row, 4)->setData(Qt::UserRole, activeRentals);
            ui->tabelaUzytkownik->item(row, 4)->setToolTip(
                "Liczba aktywnych wypożyczeń: " + QString::number(activeRentals)
                );
        }

        ui->tabelaUzytkownik_2->insertRow(row);
        setTableItem(ui->tabelaUzytkownik_2, row, 0, query.value(0));
        setTableItem(ui->tabelaUzytkownik_2, row, 1, query.value(1));
        setTableItem(ui->tabelaUzytkownik_2, row, 2, query.value(2));
        setTableItem(ui->tabelaUzytkownik_2, row, 3, query.value(3));

        QWidget *actionsWidget = new QWidget();
        actionsWidget->setStyleSheet("background-color: transparent;");

        QHBoxLayout *layout = new QHBoxLayout(actionsWidget);
        layout->setContentsMargins(2, 4, 2, 4);
        layout->setSpacing(6);

        QPushButton *saveButton = new QPushButton("Zapisz");
        QPushButton *deleteButton = new QPushButton("Usuń");

        saveButton->setIcon(QIcon(":/icons/save.png"));
        deleteButton->setIcon(QIcon(":/icons/delete.png"));

        saveButton->setIconSize(QSize(15, 15));
        deleteButton->setIconSize(QSize(15, 15));

        saveButton->setMinimumHeight(32);
        deleteButton->setMinimumHeight(32);

        saveButton->setStyleSheet(saveButtonStyle());
        deleteButton->setStyleSheet(dangerButtonStyle());

        layout->addWidget(saveButton);
        layout->addWidget(deleteButton);

        connect(saveButton, &QPushButton::clicked, this, [this, row]()
                {
                    saveUserRow(row);
                });

        connect(deleteButton, &QPushButton::clicked, this, [this, userId]()
                {
                    deleteUser(userId);
                });

        ui->tabelaUzytkownik_2->setCellWidget(row, 4, actionsWidget);

        row++;
    }

    ui->tabelaUzytkownik->setColumnHidden(0, true);
    ui->tabelaUzytkownik_2->setColumnHidden(0, true);

    configureTableColumns();
}

void MediaRent::loadItems()
{
    ui->tabelaPozycja->clear();
    ui->tabelaPozycja->setRowCount(0);
    ui->tabelaPozycja->setColumnCount(7);
    ui->tabelaPozycja->setHorizontalHeaderLabels({
        "ID", "Typ", "Tytuł", "Autor/Studio", "Wszystkie", "Dostępne", "Wypożyczone"
    });

    ui->tabelaPozycja_2->clear();
    ui->tabelaPozycja_2->setRowCount(0);
    ui->tabelaPozycja_2->setColumnCount(7);
    ui->tabelaPozycja_2->setHorizontalHeaderLabels({
        "ID", "Typ", "Tytuł", "Autor/Studio", "Ilość", "Dostępne", "Akcje"
    });

    QSqlQuery query(db);

    bool ok = query.exec(R"(
        SELECT
            Id,
            Type,
            Title,
            Creator,
            TotalCount,
            AvailableCount,
            TotalCount - AvailableCount AS BorrowedCount
        FROM dbo.Items
        ORDER BY Type, Title
    )");

    if (!ok)
    {
        QMessageBox::critical(this, "Błąd ładowania pozycji", query.lastError().text());
        return;
    }

    int row = 0;

    while (query.next())
    {
        int availableCount = query.value(5).toInt();
        QString availableDisplay = availabilityText(availableCount);
        int itemId = query.value(0).toInt();

        ui->tabelaPozycja->insertRow(row);
        setTableItem(ui->tabelaPozycja, row, 0, query.value(0));
        setTableItem(ui->tabelaPozycja, row, 1, query.value(1));
        setTableItem(ui->tabelaPozycja, row, 2, query.value(2));
        setTableItem(ui->tabelaPozycja, row, 3, query.value(3));
        setTableItem(ui->tabelaPozycja, row, 4, query.value(4));
        setTableItem(ui->tabelaPozycja, row, 5, availableDisplay);
        setTableItem(ui->tabelaPozycja, row, 6, query.value(6));

        if (ui->tabelaPozycja->item(row, 5))
            ui->tabelaPozycja->item(row, 5)->setData(Qt::UserRole, availableCount);

        ui->tabelaPozycja_2->insertRow(row);
        setTableItem(ui->tabelaPozycja_2, row, 0, query.value(0));
        setTableItem(ui->tabelaPozycja_2, row, 1, query.value(1));
        setTableItem(ui->tabelaPozycja_2, row, 2, query.value(2));
        setTableItem(ui->tabelaPozycja_2, row, 3, query.value(3));
        setTableItem(ui->tabelaPozycja_2, row, 4, query.value(4));
        setTableItem(ui->tabelaPozycja_2, row, 5, availableDisplay);

        if (ui->tabelaPozycja_2->item(row, 5))
            ui->tabelaPozycja_2->item(row, 5)->setData(Qt::UserRole, availableCount);

        if (availableCount <= 0)
        {
            markRow(
                ui->tabelaPozycja,
                row,
                QColor("#3A1F2A"),
                "Brak dostępnych egzemplarzy. Tej pozycji nie można teraz wypożyczyć."
                );

            markRow(
                ui->tabelaPozycja_2,
                row,
                QColor("#3A1F2A"),
                "Brak dostępnych egzemplarzy. Wszystkie sztuki są aktualnie wypożyczone."
                );
        }

        QWidget *actionsWidget = new QWidget();
        actionsWidget->setStyleSheet("background-color: transparent;");

        QHBoxLayout *layout = new QHBoxLayout(actionsWidget);
        layout->setContentsMargins(2, 4, 2, 4);
        layout->setSpacing(6);

        QPushButton *saveButton = new QPushButton("Zapisz");
        QPushButton *deleteButton = new QPushButton("Usuń");

        saveButton->setIcon(QIcon(":/icons/save.png"));
        deleteButton->setIcon(QIcon(":/icons/delete.png"));

        saveButton->setIconSize(QSize(15, 15));
        deleteButton->setIconSize(QSize(15, 15));

        saveButton->setMinimumHeight(32);
        deleteButton->setMinimumHeight(32);

        saveButton->setStyleSheet(saveButtonStyle());
        deleteButton->setStyleSheet(dangerButtonStyle());

        layout->addWidget(saveButton);
        layout->addWidget(deleteButton);

        connect(saveButton, &QPushButton::clicked, this, [this, row]()
                {
                    saveItemRow(row);
                });

        connect(deleteButton, &QPushButton::clicked, this, [this, itemId]()
                {
                    deleteItem(itemId);
                });

        if (availableCount <= 0)
            actionsWidget->setToolTip("Pozycja jest niedostępna, ale nadal można edytować jej dane.");

        ui->tabelaPozycja_2->setCellWidget(row, 6, actionsWidget);

        row++;
    }

    ui->tabelaPozycja->setColumnHidden(0, true);
    ui->tabelaPozycja_2->setColumnHidden(0, true);

    configureTableColumns();
}

void MediaRent::loadRentals()
{
    ui->tabelaaktualnewypoczyczenia->clear();
    ui->tabelaaktualnewypoczyczenia->setRowCount(0);
    ui->tabelaaktualnewypoczyczenia->setColumnCount(7);
    ui->tabelaaktualnewypoczyczenia->setHorizontalHeaderLabels({
        "ID", "Użytkownik", "Pozycja", "Data wypożyczenia", "Termin zwrotu", "Status", "Akcje"
    });

    QSqlQuery query(db);

    bool ok = query.exec(R"(
        SELECT
            r.Id,
            u.FirstName + N' ' + u.LastName AS UserName,
            i.Title,
            CONVERT(NVARCHAR(16), r.RentDate, 120) AS RentDate,
            CONVERT(NVARCHAR(10), r.DueDate, 120) AS DueDate,
            CASE
                WHEN CAST(r.DueDate AS DATE) < CAST(SYSDATETIME() AS DATE) THEN N'Po terminie'
                WHEN CAST(r.DueDate AS DATE) = CAST(SYSDATETIME() AS DATE) THEN N'Termin dzisiaj'
                WHEN r.DueDate < DATEADD(day, 3, SYSDATETIME()) THEN N'Zbliża się termin'
                ELSE N'Aktywne'
            END AS StatusName
        FROM dbo.Rentals r
        INNER JOIN dbo.AppUsers u ON u.Id = r.UserId
        INNER JOIN dbo.Items i ON i.Id = r.ItemId
        WHERE r.ReturnDate IS NULL
        ORDER BY r.DueDate ASC, r.RentDate DESC
    )");

    if (!ok)
    {
        QMessageBox::critical(this, "Błąd ładowania wypożyczeń", query.lastError().text());
        return;
    }

    int row = 0;

    while (query.next())
    {
        int rentalId = query.value(0).toInt();
        QString status = query.value(5).toString();

        ui->tabelaaktualnewypoczyczenia->insertRow(row);
        setTableItem(ui->tabelaaktualnewypoczyczenia, row, 0, query.value(0));
        setTableItem(ui->tabelaaktualnewypoczyczenia, row, 1, query.value(1));
        setTableItem(ui->tabelaaktualnewypoczyczenia, row, 2, query.value(2));
        setTableItem(ui->tabelaaktualnewypoczyczenia, row, 3, query.value(3));
        setTableItem(ui->tabelaaktualnewypoczyczenia, row, 4, query.value(4));
        setTableItem(ui->tabelaaktualnewypoczyczenia, row, 5, query.value(5));

        QWidget *actionsWidget = new QWidget();
        actionsWidget->setStyleSheet("background-color: transparent;");

        QHBoxLayout *layout = new QHBoxLayout(actionsWidget);
        layout->setContentsMargins(2, 4, 2, 4);
        layout->setSpacing(6);

        QPushButton *extendButton = new QPushButton("Przedłuż");
        QPushButton *returnButton = new QPushButton("Zwróć");

        extendButton->setIcon(QIcon(":/icons/extend.png"));
        returnButton->setIcon(QIcon(":/icons/return.png"));

        extendButton->setIconSize(QSize(15, 15));
        returnButton->setIconSize(QSize(15, 15));

        extendButton->setMinimumHeight(32);
        returnButton->setMinimumHeight(32);

        extendButton->setStyleSheet(actionButtonStyle());
        returnButton->setStyleSheet(actionButtonStyle());

        layout->addWidget(extendButton);
        layout->addWidget(returnButton);

        connect(extendButton, &QPushButton::clicked, this, [this, rentalId]()
                {
                    extendRental(rentalId);
                });

        connect(returnButton, &QPushButton::clicked, this, [this, rentalId]()
                {
                    returnRental(rentalId);
                });

        ui->tabelaaktualnewypoczyczenia->setCellWidget(row, 6, actionsWidget);

        if (status == "Po terminie" || status == "Termin dzisiaj")
        {
            markRow(
                ui->tabelaaktualnewypoczyczenia,
                row,
                QColor("#3A1F2A"),
                "Termin zwrotu jest dzisiaj albo już minął. Przedłuż wypożyczenie albo zwróć pozycję."
                );

            actionsWidget->setToolTip("Termin dzisiaj / po terminie — przedłuż albo zwróć.");
        }
        else if (status == "Zbliża się termin")
        {
            markRow(
                ui->tabelaaktualnewypoczyczenia,
                row,
                QColor("#3A321F"),
                "Termin zwrotu zbliża się w ciągu najbliższych 3 dni."
                );

            actionsWidget->setToolTip("Zbliża się termin zwrotu.");
        }

        row++;
    }

    ui->tabelaaktualnewypoczyczenia->setColumnHidden(0, true);

    ui->AktualneWypozyczenia->setTitle(
        "Aktualne wypożyczenia (" + QString::number(row) + ")"
        );

    configureTableColumns();
}

void MediaRent::addUser()
{
    if (!db.isOpen())
        return;

    ui->Wyszukiwarka->clear();

    isLoadingData = true;

    int row = ui->tabelaUzytkownik_2->rowCount();
    ui->tabelaUzytkownik_2->insertRow(row);

    setTableItem(ui->tabelaUzytkownik_2, row, 0, -1);
    setTableItem(ui->tabelaUzytkownik_2, row, 1, "");
    setTableItem(ui->tabelaUzytkownik_2, row, 2, "");
    setTableItem(ui->tabelaUzytkownik_2, row, 3, "");

    QWidget *actionsWidget = new QWidget();
    actionsWidget->setStyleSheet("background-color: transparent;");

    QHBoxLayout *layout = new QHBoxLayout(actionsWidget);
    layout->setContentsMargins(2, 4, 2, 4);
    layout->setSpacing(6);

    QPushButton *saveButton = new QPushButton("Zapisz");
    QPushButton *cancelButton = new QPushButton("Anuluj");

    saveButton->setIcon(QIcon(":/icons/save.png"));
    cancelButton->setIcon(QIcon(":/icons/cancel.png"));

    saveButton->setIconSize(QSize(15, 15));
    cancelButton->setIconSize(QSize(15, 15));

    saveButton->setMinimumHeight(32);
    cancelButton->setMinimumHeight(32);

    saveButton->setStyleSheet(saveButtonStyle());
    cancelButton->setStyleSheet(actionButtonStyle());

    layout->addWidget(saveButton);
    layout->addWidget(cancelButton);

    connect(saveButton, &QPushButton::clicked, this, [this, row]()
            {
                saveUserRow(row);
            });

    connect(cancelButton, &QPushButton::clicked, this, [this]()
            {
                loadAllData();
                statusBar()->showMessage("Anulowano dodawanie użytkownika.");
            });

    ui->tabelaUzytkownik_2->setCellWidget(row, 4, actionsWidget);

    markRow(
        ui->tabelaUzytkownik_2,
        row,
        QColor("#17352F"),
        "Nowy użytkownik. Uzupełnij dane i kliknij Zapisz."
        );

    ui->tabelaUzytkownik_2->setColumnHidden(0, true);

    isLoadingData = false;

    configureTableColumns();

    ui->tabelaUzytkownik_2->setCurrentCell(row, 1);
    ui->tabelaUzytkownik_2->editItem(ui->tabelaUzytkownik_2->item(row, 1));

    statusBar()->showMessage("Dodano pusty wiersz. Uzupełnij dane użytkownika i kliknij Zapisz.");
}

void MediaRent::saveUserRow(int row)
{
    if (!db.isOpen())
        return;

    QTableWidgetItem *idItem = ui->tabelaUzytkownik_2->item(row, 0);
    QTableWidgetItem *firstNameItem = ui->tabelaUzytkownik_2->item(row, 1);
    QTableWidgetItem *lastNameItem = ui->tabelaUzytkownik_2->item(row, 2);
    QTableWidgetItem *emailItem = ui->tabelaUzytkownik_2->item(row, 3);

    if (!idItem || !firstNameItem || !lastNameItem || !emailItem)
        return;

    int userId = idItem->text().toInt();

    QString firstName = normalizedText(firstNameItem->text());
    QString lastName = normalizedText(lastNameItem->text());
    QString email = normalizedText(emailItem->text());

    if (firstName.isEmpty())
    {
        QMessageBox::warning(this, "Niepoprawne dane", "Imię nie może być puste.");
        return;
    }

    if (lastName.isEmpty())
    {
        QMessageBox::warning(this, "Niepoprawne dane", "Nazwisko nie może być puste.");
        return;
    }

    if (!isValidEmail(email))
    {
        QMessageBox::warning(this, "Niepoprawny e-mail", "Podaj poprawny adres e-mail albo zostaw pole puste.");
        return;
    }

    if (!email.isEmpty() && emailExists(email, userId))
    {
        QMessageBox::warning(this, "Duplikat", "Użytkownik z takim adresem e-mail już istnieje.");
        return;
    }

    QSqlQuery query(db);

    if (userId <= 0)
    {
        query.prepare(R"(
            INSERT INTO dbo.AppUsers (FirstName, LastName, Email)
            VALUES (?, ?, ?)
        )");

        query.addBindValue(firstName);
        query.addBindValue(lastName);
        query.addBindValue(email);
    }
    else
    {
        query.prepare(R"(
            UPDATE dbo.AppUsers
            SET FirstName = ?, LastName = ?, Email = ?
            WHERE Id = ?
        )");

        query.addBindValue(firstName);
        query.addBindValue(lastName);
        query.addBindValue(email);
        query.addBindValue(userId);
    }

    if (!query.exec())
    {
        QMessageBox::critical(this, "Błąd zapisu użytkownika", query.lastError().text());
        return;
    }

    loadAllData();

    if (userId <= 0)
        statusBar()->showMessage("Dodano użytkownika.");
    else
        statusBar()->showMessage("Zapisano zmiany użytkownika.");
}

void MediaRent::deleteUser(int userId)
{
    if (userId <= 0)
    {
        loadAllData();
        return;
    }

    QSqlQuery countQuery(db);
    countQuery.prepare("SELECT COUNT(*) FROM dbo.Rentals WHERE UserId = ?");
    countQuery.addBindValue(userId);

    if (!countQuery.exec() || !countQuery.next())
    {
        QMessageBox::critical(this, "Błąd", countQuery.lastError().text());
        return;
    }

    if (countQuery.value(0).toInt() > 0)
    {
        QMessageBox::warning(
            this,
            "Nie można usunąć",
            "Nie można usunąć użytkownika, który ma historię wypożyczeń."
            );

        return;
    }

    auto result = QMessageBox::question(
        this,
        "Usuń użytkownika",
        "Czy na pewno chcesz usunąć tego użytkownika?"
        );

    if (result != QMessageBox::Yes)
        return;

    QSqlQuery deleteQuery(db);
    deleteQuery.prepare("DELETE FROM dbo.AppUsers WHERE Id = ?");
    deleteQuery.addBindValue(userId);

    if (!deleteQuery.exec())
    {
        QMessageBox::critical(this, "Błąd usuwania użytkownika", deleteQuery.lastError().text());
        return;
    }

    loadAllData();
    statusBar()->showMessage("Usunięto użytkownika.");
}

void MediaRent::addItem()
{
    if (!db.isOpen())
        return;

    ui->Wyszukiwarka->clear();

    isLoadingData = true;

    int row = ui->tabelaPozycja_2->rowCount();
    ui->tabelaPozycja_2->insertRow(row);

    setTableItem(ui->tabelaPozycja_2, row, 0, -1);
    setTableItem(ui->tabelaPozycja_2, row, 1, "Gra");
    setTableItem(ui->tabelaPozycja_2, row, 2, "");
    setTableItem(ui->tabelaPozycja_2, row, 3, "");
    setTableItem(ui->tabelaPozycja_2, row, 4, "1");
    setTableItem(ui->tabelaPozycja_2, row, 5, "1");

    QWidget *actionsWidget = new QWidget();
    actionsWidget->setStyleSheet("background-color: transparent;");

    QHBoxLayout *layout = new QHBoxLayout(actionsWidget);
    layout->setContentsMargins(2, 4, 2, 4);
    layout->setSpacing(6);

    QPushButton *saveButton = new QPushButton("Zapisz");
    QPushButton *cancelButton = new QPushButton("Anuluj");

    saveButton->setIcon(QIcon(":/icons/save.png"));
    cancelButton->setIcon(QIcon(":/icons/cancel.png"));

    saveButton->setIconSize(QSize(15, 15));
    cancelButton->setIconSize(QSize(15, 15));

    saveButton->setMinimumHeight(32);
    cancelButton->setMinimumHeight(32);

    saveButton->setStyleSheet(saveButtonStyle());
    cancelButton->setStyleSheet(actionButtonStyle());

    layout->addWidget(saveButton);
    layout->addWidget(cancelButton);

    connect(saveButton, &QPushButton::clicked, this, [this, row]()
            {
                saveItemRow(row);
            });

    connect(cancelButton, &QPushButton::clicked, this, [this]()
            {
                loadAllData();
                statusBar()->showMessage("Anulowano dodawanie pozycji.");
            });

    ui->tabelaPozycja_2->setCellWidget(row, 6, actionsWidget);

    markRow(
        ui->tabelaPozycja_2,
        row,
        QColor("#17352F"),
        "Nowa pozycja. Uzupełnij dane i kliknij Zapisz."
        );

    ui->tabelaPozycja_2->setColumnHidden(0, true);

    isLoadingData = false;

    configureTableColumns();

    ui->tabelaPozycja_2->setCurrentCell(row, 2);
    ui->tabelaPozycja_2->editItem(ui->tabelaPozycja_2->item(row, 2));

    statusBar()->showMessage("Dodano pusty wiersz. Uzupełnij dane pozycji i kliknij Zapisz.");
}

void MediaRent::saveItemRow(int row)
{
    if (!db.isOpen())
        return;

    QTableWidgetItem *idItem = ui->tabelaPozycja_2->item(row, 0);
    QTableWidgetItem *typeItem = ui->tabelaPozycja_2->item(row, 1);
    QTableWidgetItem *titleItem = ui->tabelaPozycja_2->item(row, 2);
    QTableWidgetItem *creatorItem = ui->tabelaPozycja_2->item(row, 3);
    QTableWidgetItem *totalItem = ui->tabelaPozycja_2->item(row, 4);

    if (!idItem || !typeItem || !titleItem || !creatorItem || !totalItem)
        return;

    int itemId = idItem->text().toInt();

    QString type = normalizeItemType(typeItem->text());
    QString title = normalizedText(titleItem->text());
    QString creator = normalizedText(creatorItem->text());

    bool countOk = false;
    int total = normalizedText(totalItem->text()).toInt(&countOk);

    if (type.isEmpty())
    {
        QMessageBox::warning(this, "Niepoprawny typ", "Typ musi mieć wartość: Gra albo Książka.");
        return;
    }

    if (title.isEmpty())
    {
        QMessageBox::warning(this, "Niepoprawne dane", "Tytuł nie może być pusty.");
        return;
    }

    if (!countOk || total < 0)
    {
        QMessageBox::warning(this, "Niepoprawna ilość", "Ilość musi być liczbą większą lub równą 0.");
        return;
    }

    if (itemId <= 0 && total <= 0)
    {
        QMessageBox::warning(this, "Niepoprawna ilość", "Nowa pozycja musi mieć przynajmniej 1 sztukę.");
        return;
    }

    if (itemExists(title, creator, itemId))
    {
        QMessageBox::warning(this, "Duplikat", "Taka pozycja już istnieje.");
        return;
    }

    QSqlQuery query(db);

    if (itemId <= 0)
    {
        query.prepare(R"(
            INSERT INTO dbo.Items (Type, Title, Creator, TotalCount, AvailableCount)
            VALUES (?, ?, ?, ?, ?)
        )");

        query.addBindValue(type);
        query.addBindValue(title);
        query.addBindValue(creator);
        query.addBindValue(total);
        query.addBindValue(total);
    }
    else
    {
        QSqlQuery checkQuery(db);

        checkQuery.prepare(R"(
            SELECT TotalCount, AvailableCount
            FROM dbo.Items
            WHERE Id = ?
        )");

        checkQuery.addBindValue(itemId);

        if (!checkQuery.exec() || !checkQuery.next())
        {
            QMessageBox::critical(this, "Błąd", "Nie udało się sprawdzić aktualnej liczby sztuk.");
            loadAllData();
            return;
        }

        int oldTotal = checkQuery.value(0).toInt();
        int oldAvailable = checkQuery.value(1).toInt();
        int borrowed = oldTotal - oldAvailable;

        if (total < borrowed)
        {
            QMessageBox::warning(
                this,
                "Niepoprawna ilość",
                "Nie można ustawić liczby sztuk mniejszej niż liczba aktualnie wypożyczonych egzemplarzy."
                );

            loadAllData();
            return;
        }

        int newAvailable = total - borrowed;

        query.prepare(R"(
            UPDATE dbo.Items
            SET Type = ?,
                Title = ?,
                Creator = ?,
                TotalCount = ?,
                AvailableCount = ?
            WHERE Id = ?
        )");

        query.addBindValue(type);
        query.addBindValue(title);
        query.addBindValue(creator);
        query.addBindValue(total);
        query.addBindValue(newAvailable);
        query.addBindValue(itemId);
    }

    if (!query.exec())
    {
        QMessageBox::critical(this, "Błąd zapisu pozycji", query.lastError().text());
        return;
    }

    loadAllData();

    if (itemId <= 0)
        statusBar()->showMessage("Dodano pozycję.");
    else
        statusBar()->showMessage("Zapisano zmiany pozycji.");
}

void MediaRent::deleteItem(int itemId)
{
    if (itemId <= 0)
    {
        loadAllData();
        return;
    }

    QSqlQuery countQuery(db);
    countQuery.prepare("SELECT COUNT(*) FROM dbo.Rentals WHERE ItemId = ?");
    countQuery.addBindValue(itemId);

    if (!countQuery.exec() || !countQuery.next())
    {
        QMessageBox::critical(this, "Błąd", countQuery.lastError().text());
        return;
    }

    if (countQuery.value(0).toInt() > 0)
    {
        QMessageBox::warning(
            this,
            "Nie można usunąć",
            "Nie można usunąć pozycji, która ma historię wypożyczeń."
            );

        return;
    }

    auto result = QMessageBox::question(
        this,
        "Usuń pozycję",
        "Czy na pewno chcesz usunąć tę pozycję?"
        );

    if (result != QMessageBox::Yes)
        return;

    QSqlQuery deleteQuery(db);
    deleteQuery.prepare("DELETE FROM dbo.Items WHERE Id = ?");
    deleteQuery.addBindValue(itemId);

    if (!deleteQuery.exec())
    {
        QMessageBox::critical(this, "Błąd usuwania pozycji", deleteQuery.lastError().text());
        return;
    }

    loadAllData();
    statusBar()->showMessage("Usunięto pozycję.");
}

bool MediaRent::emailExists(const QString &email, int ignoredUserId)
{
    if (email.trimmed().isEmpty())
        return false;

    QSqlQuery query(db);

    if (ignoredUserId > 0)
    {
        query.prepare(R"(
            SELECT COUNT(*)
            FROM dbo.AppUsers
            WHERE Email = ?
              AND Id <> ?
        )");

        query.addBindValue(email);
        query.addBindValue(ignoredUserId);
    }
    else
    {
        query.prepare(R"(
            SELECT COUNT(*)
            FROM dbo.AppUsers
            WHERE Email = ?
        )");

        query.addBindValue(email);
    }

    if (!query.exec() || !query.next())
        return false;

    return query.value(0).toInt() > 0;
}

bool MediaRent::itemExists(const QString &title, const QString &creator, int ignoredItemId)
{
    QSqlQuery query(db);

    if (ignoredItemId > 0)
    {
        query.prepare(R"(
            SELECT COUNT(*)
            FROM dbo.Items
            WHERE Title = ?
              AND ISNULL(Creator, N'') = ?
              AND Id <> ?
        )");

        query.addBindValue(title);
        query.addBindValue(creator);
        query.addBindValue(ignoredItemId);
    }
    else
    {
        query.prepare(R"(
            SELECT COUNT(*)
            FROM dbo.Items
            WHERE Title = ?
              AND ISNULL(Creator, N'') = ?
        )");

        query.addBindValue(title);
        query.addBindValue(creator);
    }

    if (!query.exec() || !query.next())
        return false;

    return query.value(0).toInt() > 0;
}

void MediaRent::rentSelectedItem()
{
    if (selectedUserId == -1 || selectedItemId == -1)
    {
        QMessageBox::warning(this, "Brak wyboru", "Wybierz użytkownika i pozycję.");
        return;
    }

    if (selectedItemAvailable <= 0)
    {
        QMessageBox::warning(this, "Brak dostępnych sztuk", "Ta pozycja nie jest dostępna.");
        return;
    }

    if (!db.transaction())
    {
        QMessageBox::critical(this, "Błąd transakcji", db.lastError().text());
        return;
    }

    QSqlQuery updateItem(db);

    updateItem.prepare(R"(
        UPDATE dbo.Items
        SET AvailableCount = AvailableCount - 1
        WHERE Id = ? AND AvailableCount > 0
    )");

    updateItem.addBindValue(selectedItemId);

    if (!updateItem.exec())
    {
        db.rollback();
        QMessageBox::critical(this, "Błąd aktualizacji pozycji", updateItem.lastError().text());
        return;
    }

    if (updateItem.numRowsAffected() == 0)
    {
        db.rollback();
        QMessageBox::warning(this, "Brak dostępnych sztuk", "Ktoś już wypożyczył ostatnią dostępną sztukę.");
        loadAllData();
        return;
    }

    QSqlQuery insertRental(db);

    insertRental.prepare(R"(
        INSERT INTO dbo.Rentals (UserId, ItemId, RentDate, DueDate, ReturnDate, Status)
        VALUES (?, ?, SYSDATETIME(), DATEADD(day, 14, SYSDATETIME()), NULL, N'Aktywne')
    )");

    insertRental.addBindValue(selectedUserId);
    insertRental.addBindValue(selectedItemId);

    if (!insertRental.exec())
    {
        db.rollback();
        QMessageBox::critical(this, "Błąd wypożyczenia", insertRental.lastError().text());
        return;
    }

    if (!db.commit())
    {
        db.rollback();
        QMessageBox::critical(this, "Błąd zatwierdzania", db.lastError().text());
        return;
    }

    loadAllData();
    statusBar()->showMessage("Wypożyczono pozycję.");
}

void MediaRent::returnRental(int rentalId)
{
    QSqlQuery selectQuery(db);

    selectQuery.prepare(R"(
        SELECT ItemId
        FROM dbo.Rentals
        WHERE Id = ? AND ReturnDate IS NULL
    )");

    selectQuery.addBindValue(rentalId);

    if (!selectQuery.exec() || !selectQuery.next())
    {
        QMessageBox::critical(this, "Błąd zwrotu", "Nie znaleziono aktywnego wypożyczenia.");
        loadAllData();
        return;
    }

    int itemId = selectQuery.value(0).toInt();

    if (!db.transaction())
    {
        QMessageBox::critical(this, "Błąd transakcji", db.lastError().text());
        return;
    }

    QSqlQuery updateRental(db);

    updateRental.prepare(R"(
        UPDATE dbo.Rentals
        SET ReturnDate = SYSDATETIME(),
            Status = N'Zwrócone'
        WHERE Id = ? AND ReturnDate IS NULL
    )");

    updateRental.addBindValue(rentalId);

    if (!updateRental.exec())
    {
        db.rollback();
        QMessageBox::critical(this, "Błąd aktualizacji wypożyczenia", updateRental.lastError().text());
        return;
    }

    QSqlQuery updateItem(db);

    updateItem.prepare(R"(
        UPDATE dbo.Items
        SET AvailableCount = AvailableCount + 1
        WHERE Id = ? AND AvailableCount < TotalCount
    )");

    updateItem.addBindValue(itemId);

    if (!updateItem.exec())
    {
        db.rollback();
        QMessageBox::critical(this, "Błąd aktualizacji pozycji", updateItem.lastError().text());
        return;
    }

    if (updateItem.numRowsAffected() == 0)
    {
        db.rollback();

        QMessageBox::warning(
            this,
            "Błąd danych",
            "Nie można zwiększyć liczby dostępnych sztuk. Sprawdź dane pozycji."
            );

        loadAllData();
        return;
    }

    if (!db.commit())
    {
        db.rollback();
        QMessageBox::critical(this, "Błąd zatwierdzania zwrotu", db.lastError().text());
        return;
    }

    loadAllData();
    statusBar()->showMessage("Zwrócono pozycję.");
}

void MediaRent::extendRental(int rentalId)
{
    if (!db.isOpen())
        return;

    bool ok = false;

    int days = QInputDialog::getInt(
        this,
        "Przedłuż wypożyczenie",
        "O ile dni przedłużyć termin zwrotu?",
        7,
        1,
        60,
        1,
        &ok
        );

    if (!ok)
        return;

    auto result = QMessageBox::question(
        this,
        "Potwierdź przedłużenie",
        "Czy na pewno chcesz przedłużyć wypożyczenie o "
            + QString::number(days)
            + " dni?"
        );

    if (result != QMessageBox::Yes)
        return;

    QSqlQuery query(db);

    query.prepare(R"(
        UPDATE dbo.Rentals
        SET DueDate = DATEADD(day, ?, DueDate)
        WHERE Id = ?
          AND ReturnDate IS NULL
    )");

    query.addBindValue(days);
    query.addBindValue(rentalId);

    if (!query.exec())
    {
        QMessageBox::critical(this, "Błąd przedłużenia", query.lastError().text());
        return;
    }

    if (query.numRowsAffected() == 0)
    {
        QMessageBox::warning(
            this,
            "Nie można przedłużyć",
            "Nie znaleziono aktywnego wypożyczenia. Możliwe, że zostało już zwrócone."
            );

        loadAllData();
        return;
    }

    loadAllData();
    statusBar()->showMessage("Przedłużono termin zwrotu.");
}

void MediaRent::clearSelection()
{
    selectedUserId = -1;
    selectedItemId = -1;
    selectedItemAvailable = 0;

    ui->tabelaUzytkownik->clearSelection();
    ui->tabelaPozycja->clearSelection();

    ui->Wypozycz->setEnabled(false);
}

void MediaRent::updateRentButtonState()
{
    bool canRent =
        selectedUserId != -1 &&
        selectedItemId != -1 &&
        selectedItemAvailable > 0;

    ui->Wypozycz->setEnabled(canRent);
}

void MediaRent::exportRentalsToCsv()
{
    if (!db.isOpen())
        return;

    QString fileName = QFileDialog::getSaveFileName(
        this,
        "Eksportuj wypożyczenia",
        "wypozyczenia.csv",
        "CSV (*.csv)"
        );

    if (fileName.isEmpty())
        return;

    QFile file(fileName);

    if (!file.open(QIODevice::WriteOnly | QIODevice::Text))
    {
        QMessageBox::warning(this, "Błąd", "Nie udało się otworzyć pliku do zapisu.");
        return;
    }

    QTextStream out(&file);

    out << "ID;Uzytkownik;Pozycja;Data wypozyczenia;Termin zwrotu;Status\n";

    QSqlQuery query(db);

    bool ok = query.exec(R"(
        SELECT
            r.Id,
            u.FirstName + N' ' + u.LastName,
            i.Title,
            CONVERT(NVARCHAR(16), r.RentDate, 120),
            CONVERT(NVARCHAR(10), r.DueDate, 120),
            CASE
                WHEN r.ReturnDate IS NOT NULL THEN N'Zwrócone'
                WHEN CAST(r.DueDate AS DATE) < CAST(SYSDATETIME() AS DATE) THEN N'Po terminie'
                WHEN CAST(r.DueDate AS DATE) = CAST(SYSDATETIME() AS DATE) THEN N'Termin dzisiaj'
                WHEN r.DueDate < DATEADD(day, 3, SYSDATETIME()) THEN N'Zbliża się termin'
                ELSE N'Aktywne'
            END
        FROM dbo.Rentals r
        INNER JOIN dbo.AppUsers u ON u.Id = r.UserId
        INNER JOIN dbo.Items i ON i.Id = r.ItemId
        ORDER BY r.RentDate DESC
    )");

    if (!ok)
    {
        QMessageBox::critical(this, "Błąd eksportu", query.lastError().text());
        return;
    }

    while (query.next())
    {
        out << query.value(0).toString() << ";"
            << query.value(1).toString() << ";"
            << query.value(2).toString() << ";"
            << query.value(3).toString() << ";"
            << query.value(4).toString() << ";"
            << query.value(5).toString() << "\n";
    }

    file.close();

    statusBar()->showMessage("Wyeksportowano wypożyczenia do CSV.");
}

void MediaRent::applySearchFilter(const QString &text)
{
    QString searched = text.trimmed().toLower();

    QList<QTableWidget*> tables = {
        ui->tabelaUzytkownik,
        ui->tabelaPozycja,
        ui->tabelaaktualnewypoczyczenia,
        ui->tabelaUzytkownik_2,
        ui->tabelaPozycja_2
    };

    for (QTableWidget *table : tables)
    {
        for (int row = 0; row < table->rowCount(); row++)
        {
            bool visible = searched.isEmpty();

            for (int col = 0; col < table->columnCount(); col++)
            {
                QTableWidgetItem *item = table->item(row, col);

                if (item && item->text().toLower().contains(searched))
                {
                    visible = true;
                    break;
                }
            }

            table->setRowHidden(row, !visible);
        }
    }
}

void MediaRent::setTableItem(QTableWidget *table, int row, int column, const QVariant &value)
{
    QTableWidgetItem *item = new QTableWidgetItem(value.toString());
    item->setData(Qt::UserRole, value);

    Qt::ItemFlags flags = item->flags();

    if (table == ui->tabelaUzytkownik_2)
    {
        if (column == 0 || column == 4)
            flags &= ~Qt::ItemIsEditable;
        else
            flags |= Qt::ItemIsEditable;
    }
    else if (table == ui->tabelaPozycja_2)
    {
        if (column == 0 || column == 5 || column == 6)
            flags &= ~Qt::ItemIsEditable;
        else
            flags |= Qt::ItemIsEditable;
    }
    else
    {
        flags &= ~Qt::ItemIsEditable;
    }

    item->setFlags(flags);
    table->setItem(row, column, item);
}

void MediaRent::markRow(QTableWidget *table, int row, const QColor &color, const QString &tooltip)
{
    for (int col = 0; col < table->columnCount(); col++)
    {
        QTableWidgetItem *item = table->item(row, col);

        if (item)
        {
            item->setBackground(QBrush(color));
            item->setToolTip(tooltip);
        }
    }
}