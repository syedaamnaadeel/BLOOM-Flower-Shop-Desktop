#include <QtWidgets>
#include <cmath>
#include "structures.h"

// Draws the bouquet: wrapping paper, stems and one bloom per chosen flower
class BouquetView : public QWidget {
public:
    const int* qty;
    BouquetView(const int* q) : qty(q) { setMinimumSize(300, 330); }
    void paintEvent(QPaintEvent*) override {
        QPainter p(this); p.setRenderHint(QPainter::Antialiasing);
        p.translate(width() / 2.0, 120);
        int total = 0, k = 0; for (int i = 0; i < FLOWERS; i++) total += qty[i];
        if (!total) { p.drawText(QRect(-140, 0, 280, 40), Qt::AlignCenter, "Add flowers to build your bouquet"); return; }
        double spread = std::min(100.0, 30 * std::sqrt(total - 1.0)), size = total > 15 ? .65 : total > 8 ? .8 : 1;
        auto spot = [&](int j) { double d = std::sqrt((j + .35) / total) * spread, a = j * 2.4;
            return QPointF(std::cos(a) * d * 1.15, std::sin(a) * d * .7); };
        p.setPen(QPen(QColor("#4f8557"), 4));
        for (int j = 0; j < total; j++) p.drawLine(spot(j), QPointF(0, 195));
        p.setPen(Qt::NoPen); p.setBrush(QColor("#d9c7f0"));
        p.drawPolygon(QPolygonF({{-120, 40}, {0, 120}, {120, 40}, {30, 200}, {-30, 200}}));
        for (int i = 0; i < FLOWERS; i++) for (int c = 0; c < qty[i]; c++) {
            p.save(); p.translate(spot(k++)); p.scale(size, size);
            p.setPen(QColor(0, 0, 0, 50)); p.setBrush(QColor(flowers[i].color));
            for (int n = 0; n < flowers[i].petals; n++) { p.drawEllipse(QRectF(-9, -32, 18, 30)); p.rotate(360.0 / flowers[i].petals); }
            p.setBrush(QColor(i == 4 ? "#6b3f1d" : "#ffd166")); p.drawEllipse(QPointF(0, 0), 9, 9);
            p.restore();
        }
        p.setPen(Qt::NoPen); p.setBrush(QColor(247, 200, 217, 240));
        p.drawPolygon(QPolygonF({{-110, 70}, {20, 130}, {110, 70}, {30, 205}, {-30, 205}}));
        p.setBrush(QColor("#b83b6e")); p.drawEllipse(QRectF(-36, 140, 34, 18)); p.drawEllipse(QRectF(2, 140, 34, 18));
    }
};

static QPushButton* button(const QString& text, QLayout* to) { auto* b = new QPushButton(text); to->addWidget(b); return b; }
static QLabel* label(const QString& text, const char* name, QLayout* to) {
    auto* l = new QLabel(text); l->setObjectName(name); l->setWordWrap(true); to->addWidget(l); return l; }
static QString money(int n) { return "Rs " + QString::number(n); }
static QString describe(const Order& o) { QStringList s; for (int i = 0; i < FLOWERS; i++)
    if (o.qty[i]) s << QString("%1 x %2").arg(o.qty[i]).arg(QString::fromStdString(flowers[i].name)); return s.join(", "); }

class Bloom : public QWidget {
    int bouquet[FLOWERS] = {0}; int order[FLOWERS]; bool admin = false;
    LinkedList cart; Stack undo; Queue orders;
    QStackedWidget* pages; QWidget* menu; QLineEdit *address, *search; QComboBox *sort, *area;
    QTableWidget* table; BouquetView* view; QLabel *price, *cartText, *orderText; QListWidget* cartList; QPushButton *serve, *edit;

    void go(int page) {
        const char* names[] = {"login", "flowers", "cart", "orders"};
        pages->setCurrentIndex(page); address->setText(QString("www.bloom-flowers.com/") + names[page]);
        menu->setVisible(page != 0); refresh();
        auto* fade = new QGraphicsOpacityEffect; pages->currentWidget()->setGraphicsEffect(fade);
        auto* a = new QPropertyAnimation(fade, "opacity", fade); a->setDuration(400); a->setStartValue(0); a->setEndValue(1); a->start();
    }
    int selected() { int r = table->currentRow(); return r < 0 ? -1 : table->item(r, 0)->data(Qt::UserRole).toInt(); }
    void refresh() {
        // order the table: BST for price, bubble sort for name
        for (int i = 0; i < FLOWERS; i++) order[i] = i;
        if (sort->currentIndex() == 1) { TreeNode* root = nullptr; for (int i = 0; i < FLOWERS; i++) insert(root, i);
            int n = 0; inorder(root, order, n);
            std::function<void(TreeNode*)> drop = [&](TreeNode* t) { if (t) { drop(t->left); drop(t->right); delete t; } }; drop(root); }
        else bubbleSort(order, FLOWERS, false);
        int keep = selected(), row = 0, exact = binarySearch(order, sort->currentIndex() ? 0 : FLOWERS, search->text().toStdString());
        table->setRowCount(0);
        for (int i : order) {
            QString name = QString::fromStdString(flowers[i].name);
            if (exact >= 0 ? i != exact : !name.contains(search->text(), Qt::CaseInsensitive)) continue;
            table->insertRow(row);
            auto* item = new QTableWidgetItem(name); item->setData(Qt::UserRole, i); table->setItem(row, 0, item);
            table->setItem(row, 1, new QTableWidgetItem(money(flowers[i].price)));
            table->setItem(row, 2, new QTableWidgetItem(QString::number(bouquet[i])));
            if (i == keep) table->selectRow(row);
            row++;
        }
        int n = 0, sub = 0; for (int i = 0; i < FLOWERS; i++) { n += bouquet[i]; sub += bouquet[i] * flowers[i].price; }
        int pct = discountPercent(n);
        price->setText(QString("<b>%1 flowers</b><br>Subtotal %2, %3% off<br><span style='font-size:22px;color:#b83b6e'>%4</span>")
            .arg(n).arg(money(sub)).arg(pct).arg(money(sub - sub * pct / 100)));
        view->update();
        cartList->clear(); int total = 0;
        for (Node* c = cart.head; c; c = c->next) { cartList->addItem(describe(c->data) + "  =  " + money(c->data.total)); total += c->data.total; }
        cartText->setText("<b>Cart total: " + money(total) + "</b>");
        QString o; for (int i = 0; i < orders.count; i++) { const Order& x = orders.at(i);
            o += QString("<p><b>%1. %2</b>, %3 (%4 stops)<br>%5<br>%6</p>").arg(i + 1).arg(QString::fromStdString(x.customer).toHtmlEscaped())
                .arg(QString::fromStdString(x.area)).arg(stopsTo(area->findText(QString::fromStdString(x.area))))
                .arg(describe(x)).arg(money(x.total)); }
        orderText->setText(o.isEmpty() ? "No orders waiting." : o);
        serve->setVisible(admin); edit->setVisible(admin);
    }
public:
    Bloom() {
        setObjectName("window"); setWindowTitle("BLOOM Flower Shop"); resize(1000, 760);
        auto* root = new QVBoxLayout(this);
        auto* bar = new QHBoxLayout; root->addLayout(bar);
        auto *back = button("◀", bar), *forward = button("▶", bar), *home = button("⌂", bar);
        address = new QLineEdit; address->setReadOnly(true); bar->addWidget(address);
        auto* card = new QFrame; card->setObjectName("card"); card->setMaximumWidth(900);
        auto* mid = new QHBoxLayout; mid->addWidget(card); root->addLayout(mid);
        auto* body = new QVBoxLayout(card);
        label("BLOOM 🌸", "logo", body);
        label("Where Every Flower Tells a Story.<br><small>Made by Syeda Amna Adeel (BCS 112F), Nabiha Kamran (BCS 143F) &amp; Anum Akhter (BCS 253F)</small>", "banner", body);        
        menu = new QWidget; auto* m = new QHBoxLayout(menu); body->addWidget(menu);
        auto *toFlowers = button("Bouquet Builder", m), *toCart = button("Cart", m), *toOrders = button("Orders", m), *out = button("Sign out", m);
        pages = new QStackedWidget; body->addWidget(pages);
        auto newPage = [&] { auto* w = new QWidget; pages->addWidget(w); return new QVBoxLayout(w); };

        auto* login = newPage(); auto* form = new QVBoxLayout; form->setContentsMargins(220, 30, 220, 0); login->addLayout(form);
        auto *user = new QLineEdit, *pass = new QLineEdit; user->setPlaceholderText("Username"); pass->setPlaceholderText("Password");
        pass->setEchoMode(QLineEdit::Password); form->addWidget(user); form->addWidget(pass);
        auto* signIn = button("Sign in", form);
        label("Demo accounts: admin / bloom123 · trial / flower123", "hint", form); login->addStretch();

        auto* shop = new QHBoxLayout; newPage()->addLayout(shop);
        auto* left = new QVBoxLayout; shop->addLayout(left);
        search = new QLineEdit; search->setPlaceholderText("Search flowers"); left->addWidget(search);
        sort = new QComboBox; sort->addItems({"Sort by name", "Sort by price"}); left->addWidget(sort);
        table = new QTableWidget(0, 3); table->setHorizontalHeaderLabels({"Flower", "Price", "Qty"});
        table->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch); table->verticalHeader()->hide();
        table->setSelectionBehavior(QAbstractItemView::SelectRows); table->setSelectionMode(QAbstractItemView::SingleSelection);
        table->setEditTriggers(QAbstractItemView::NoEditTriggers); left->addWidget(table);
        auto* row = new QHBoxLayout; left->addLayout(row);
        auto *add = button("+ Add", row), *remove = button("− Remove", row), *back1 = button("Undo add", row);
        edit = button("Change price", left);
        auto* right = new QVBoxLayout; shop->addLayout(right);
        view = new BouquetView(bouquet); right->addWidget(view);
        price = label("", "price", right); auto* toBasket = button("Add bouquet to cart", right);

        auto* c = newPage(); cartList = new QListWidget; c->addWidget(cartList); cartText = label("", "price", c);
        auto* drop = button("Remove selected", c);
        auto* name = new QLineEdit; name->setPlaceholderText("Your name"); c->addWidget(name);
        area = new QComboBox; for (auto a : areaNames) area->addItem(a); area->setCurrentIndex(1); c->addWidget(area);
        auto* place = button("Place order", c);

        auto* o = newPage(); orderText = label("", "price", o); o->addStretch(); serve = button("Deliver next order", o);

        connect(signIn, &QPushButton::clicked, this, [=] {
            bool a = user->text() == "admin" && pass->text() == "bloom123", t = user->text() == "trial" && pass->text() == "flower123";
            if (!a && !t) { QMessageBox::warning(this, "BLOOM", "Wrong username or password."); return; }
            admin = a; pass->clear(); go(1); });
        connect(pass, &QLineEdit::returnPressed, signIn, &QPushButton::click);
        connect(back, &QPushButton::clicked, this, [=] { if (pages->currentIndex() > 1) go(pages->currentIndex() - 1); });
        connect(forward, &QPushButton::clicked, this, [=] { int i = pages->currentIndex(); if (i > 0 && i < 3) go(i + 1); });
        connect(home, &QPushButton::clicked, this, [=] { if (pages->currentIndex()) go(1); });
        connect(toFlowers, &QPushButton::clicked, this, [=] { go(1); });
        connect(toCart, &QPushButton::clicked, this, [=] { go(2); });
        connect(toOrders, &QPushButton::clicked, this, [=] { go(3); });
        connect(out, &QPushButton::clicked, this, [=] { for (int& q : bouquet) q = 0; undo.top = -1; cart.clear(); user->clear(); admin = false; go(0); });
        connect(search, &QLineEdit::textChanged, this, [=] { refresh(); });
        connect(sort, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [=] { refresh(); });
        connect(add, &QPushButton::clicked, this, [=] { int i = selected(); if (i >= 0 && bouquet[i] < 20 && undo.push(i)) bouquet[i]++; refresh(); });
        connect(remove, &QPushButton::clicked, this, [=] { int i = selected(); if (i >= 0 && bouquet[i]) bouquet[i]--; refresh(); });
        connect(back1, &QPushButton::clicked, this, [=] { int i; while (undo.pop(i)) if (bouquet[i]) { bouquet[i]--; break; } refresh(); });
        connect(edit, &QPushButton::clicked, this, [=] { int i = selected(); if (i < 0) return; bool ok;
            int v = QInputDialog::getInt(this, "Price", "New price (Rs)", flowers[i].price, 1, 100000, 1, &ok);
            if (ok) flowers[i].price = v; refresh(); });
        connect(toBasket, &QPushButton::clicked, this, [=] { Order x; int n = 0, sub = 0;
            for (int i = 0; i < FLOWERS; i++) { x.qty[i] = bouquet[i]; n += bouquet[i]; sub += bouquet[i] * flowers[i].price; }
            if (!n) return; x.total = sub - sub * discountPercent(n) / 100; cart.insertEnd(x);
            for (int& q : bouquet) q = 0; undo.top = -1; go(2); });
        connect(drop, &QPushButton::clicked, this, [=] { if (cartList->currentRow() >= 0) cart.removeAt(cartList->currentRow()); refresh(); });
        connect(place, &QPushButton::clicked, this, [=] {
            if (!cart.head || name->text().trimmed().isEmpty()) { QMessageBox::information(this, "BLOOM", "Add a bouquet and enter your name."); return; }
            while (cart.head) { Order x = cart.head->data; x.customer = name->text().toStdString(); x.area = area->currentText().toStdString();
                if (!orders.enqueue(x)) { QMessageBox::warning(this, "BLOOM", "Order queue is full."); break; } cart.removeAt(0); }
            name->clear(); go(3); });
        connect(serve, &QPushButton::clicked, this, [=] { orders.dequeue(); refresh(); });
        go(0);
    }
};

int main(int argc, char** argv) {
    QApplication app(argc, argv);
    QFile style(":/style.qss"); if (style.open(QIODevice::ReadOnly)) app.setStyleSheet(style.readAll());
    Bloom window; window.show();
    return app.exec();
}
