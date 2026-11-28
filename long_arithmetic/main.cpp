#include <QApplication>
#include <QWidget>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLineEdit>
#include <QPushButton>
#include <QLabel>
#include <QVector>
#include <QRegularExpressionValidator>
#include <QTabWidget>
#include <QGroupBox>

static QString strip(const QString &s)
{
    QString r = s;
    while (r.size() > 1 && r[0] == '0') r.remove(0, 1);
    return r.isEmpty() ? "0" : r;
}

static QString addAbs(QString a, QString b)
{
    if (a.size() < b.size()) std::swap(a, b);
    int diff = a.size() - b.size();
    QString res;
    int carry = 0;
    for (int i = a.size() - 1; i >= -1; --i) {
        int da = (i >= 0) ? a[i].digitValue() : 0;
        int db = (i - diff >= 0) ? b[i - diff].digitValue() : 0;
        if (i < 0 && carry == 0) break;
        int s = da + db + carry;
        res.prepend(QChar('0' + s % 10));
        carry = s / 10;
    }
    return strip(res);
}

static QString subAbs(QString a, QString b)
{
    int diff = a.size() - b.size();
    QString res;
    int borrow = 0;
    for (int i = a.size() - 1; i >= 0; --i) {
        int da = a[i].digitValue();
        int db = (i - diff >= 0) ? b[i - diff].digitValue() : 0;
        int d = da - db - borrow;
        if (d < 0) { d += 10; borrow = 1; } else borrow = 0;
        res.prepend(QChar('0' + d));
    }
    return strip(res);
}

static int cmpAbs(const QString &a, const QString &b)
{
    if (a.size() != b.size()) return a.size() < b.size() ? -1 : 1;
    if (a == b) return 0;
    return a < b ? -1 : 1;
}

static void split(const QString &s, bool &neg, QString &ip, QString &fp)
{
    QString t = s.trimmed();
    neg = false;
    if (t.startsWith('-')) { neg = true; t.remove(0, 1); }
    int dot = t.indexOf('.');
    if (dot == -1) { ip = t; fp = ""; }
    else { ip = t.left(dot); fp = t.mid(dot + 1); }
    if (ip.isEmpty()) ip = "0";
    while (fp.endsWith('0')) fp.chop(1);
    while (ip.size() > 1 && ip[0] == '0') ip.remove(0, 1);
}

static QString join(bool neg, QString ip, QString fp)
{
    while (ip.size() > 1 && ip[0] == '0') ip.remove(0, 1);
    while (fp.endsWith('0')) fp.chop(1);
    if (ip == "0" && fp.isEmpty()) return "0";
    return (neg ? "-" : "") + ip + (fp.isEmpty() ? "" : "." + fp);
}

static QString add(QString A, QString B)
{
    bool na, nb; QString ia, fa, ib, fb;
    split(A, na, ia, fa);
    split(B, nb, ib, fb);

    int flen = qMax(fa.size(), fb.size());
    fa = fa.leftJustified(flen, '0');
    fb = fb.leftJustified(flen, '0');

    QString a = strip(ia + fa);
    QString b = strip(ib + fb);

    QString r;
    bool neg;
    if (na == nb) {
        r = addAbs(a, b);
        neg = na;
    } else {
        int c = cmpAbs(a, b);
        if (c == 0) return "0";
        if (c > 0) {
            r = subAbs(a, b);
            neg = na;
        } else {
            r = subAbs(b, a);
            neg = nb;
        }
    }

    QString ri, rf;
    if (flen > 0) {
        if (r.size() <= flen) {
            r = QString(flen - r.size() + 1, '0') + r;
        }
        ri = r.left(r.size() - flen);
        rf = r.mid(r.size() - flen);
    } else {
        ri = r;
        rf = "";
    }

    return join(neg, ri, rf);
}

static QString sub(QString A, QString B)
{
    if (B.startsWith('-')) B.remove(0, 1);
    else B.prepend('-');
    return add(A, B);
}

static QString mul(QString A, QString B)
{
    bool na, nb; QString ia, fa, ib, fb;
    split(A, na, ia, fa); split(B, nb, ib, fb);

    QString a = strip(ia + fa), b = strip(ib + fb);
    if (a == "0" || b == "0") return "0";

    QVector<int> res(a.size() + b.size(), 0);
    for (int i = a.size() - 1; i >= 0; --i)
        for (int j = b.size() - 1; j >= 0; --j) {
            int s = (a[i].digitValue()) * (b[j].digitValue()) + res[i + j + 1];
            res[i + j + 1] = s % 10;
            res[i + j] += s / 10;
        }

    QString r;
    for (int v : res) if (!(r.isEmpty() && v == 0)) r += QChar('0' + v);

    int flen = fa.size() + fb.size();
    if (flen > 0) {
        if (r.size() <= flen) r = QString(flen - r.size() + 1, '0') + r;
        r.insert(r.size() - flen, '.');
    }
    return join(na != nb, r.section('.', 0, 0), r.section('.', 1));
}

static QString div(QString A, QString B)
{
    bool na, nb; QString ia, fa, ib, fb;
    split(A, na, ia, fa); split(B, nb, ib, fb);

    QString a = strip(ia + fa), b = strip(ib + fb);
    if (b == "0") return "Деление на ноль!";

    const int PREC = 40;
    int shift = fb.size() - fa.size() + PREC;
    if (shift > 0) a += QString(shift, '0');
    else if (shift < 0) b += QString(-shift, '0');

    QString res, rem;
    for (QChar ch : a) {
        rem += ch;
        rem = strip(rem);
        int d = 0;
        while (cmpAbs(rem, b) >= 0) { rem = subAbs(rem, b); ++d; }
        res += QChar('0' + d);
    }
    res = strip(res);

    if (res.size() <= PREC) res = QString(PREC - res.size() + 1, '0') + res;
    res.insert(res.size() - PREC, '.');

    return join(na != nb, res.section('.', 0, 0), res.section('.', 1));
}

static int signOf(const QString &s)
{
    bool neg; QString ip, fp;
    split(s, neg, ip, fp);
    if (ip == "0" && fp.isEmpty()) return 0;
    return neg ? -1 : 1;
}

class PredicateWindow : public QWidget
{
public:
    PredicateWindow(QWidget *parent = nullptr) : QWidget(parent)
    {
        setWindowTitle("Длинная арифметика");
        QVBoxLayout *mainLayout = new QVBoxLayout(this);

        QTabWidget *tabs = new QTabWidget(this);
        mainLayout->addWidget(tabs);

        QWidget *tabCalc = new QWidget;
        QVBoxLayout *vCalc = new QVBoxLayout(tabCalc);

        QLineEdit *c_a = new QLineEdit; c_a->setPlaceholderText("Первое число");
        QLineEdit *c_b = new QLineEdit; c_b->setPlaceholderText("Второе число");
        QLabel *c_res = new QLabel("Результат:");
        c_res->setStyleSheet("font-weight: bold; color: darkblue; margin-top: 10px;");
        c_res->setWordWrap(true);

        QHBoxLayout *c_btns = new QHBoxLayout;
        QPushButton *btnAdd = new QPushButton("+");
        QPushButton *btnSub = new QPushButton("-");
        QPushButton *btnMul = new QPushButton("×");
        QPushButton *btnDiv = new QPushButton("÷");
        c_btns->addWidget(btnAdd); c_btns->addWidget(btnSub);
        c_btns->addWidget(btnMul); c_btns->addWidget(btnDiv);

        vCalc->addWidget(c_a);
        vCalc->addWidget(c_b);
        vCalc->addLayout(c_btns);
        vCalc->addWidget(c_res);
        vCalc->addStretch();

        QObject::connect(btnAdd, &QPushButton::clicked, [=]{ c_res->setText("Результат: " + add(c_a->text(), c_b->text())); });
        QObject::connect(btnSub, &QPushButton::clicked, [=]{ c_res->setText("Результат: " + sub(c_a->text(), c_b->text())); });
        QObject::connect(btnMul, &QPushButton::clicked, [=]{ c_res->setText("Результат: " + mul(c_a->text(), c_b->text())); });
        QObject::connect(btnDiv, &QPushButton::clicked, [=]{ c_res->setText("Результат: " + div(c_a->text(), c_b->text())); });

        tabs->addTab(tabCalc, "Калькулятор (Длинная арифметика)");

        QWidget *tabDouble = new QWidget;
        QVBoxLayout *vDouble = new QVBoxLayout(tabDouble);

        QLineEdit *d_ax = new QLineEdit; d_ax->setPlaceholderText("Ax");
        QLineEdit *d_ay = new QLineEdit; d_ay->setPlaceholderText("Ay");
        QLineEdit *d_bx = new QLineEdit; d_bx->setPlaceholderText("Bx");
        QLineEdit *d_by = new QLineEdit; d_by->setPlaceholderText("By");
        QLineEdit *d_px = new QLineEdit; d_px->setPlaceholderText("Px");
        QLineEdit *d_py = new QLineEdit; d_py->setPlaceholderText("Py");

        QHBoxLayout *d_row1 = new QHBoxLayout; d_row1->addWidget(new QLabel("A:")); d_row1->addWidget(d_ax); d_row1->addWidget(d_ay);
        QHBoxLayout *d_row2 = new QHBoxLayout; d_row2->addWidget(new QLabel("B:")); d_row2->addWidget(d_bx); d_row2->addWidget(d_by);
        QHBoxLayout *d_row3 = new QHBoxLayout; d_row3->addWidget(new QLabel("P:")); d_row3->addWidget(d_px); d_row3->addWidget(d_py);

        QPushButton *d_btnCalc = new QPushButton("Вычислить");
        QPushButton *d_btnExample = new QPushButton("Загрузить пример (10^19)");

        QLabel *d_res = new QLabel("Результат ");
        d_res->setStyleSheet("font-weight: bold; color: darkred;");
        d_res->setWordWrap(true);

        vDouble->addLayout(d_row1);
        vDouble->addLayout(d_row2);
        vDouble->addLayout(d_row3);
        vDouble->addWidget(d_btnCalc);
        vDouble->addWidget(d_btnExample);
        vDouble->addWidget(d_res);
        vDouble->addStretch();

        QWidget *tabLong = new QWidget;
        QVBoxLayout *vLong = new QVBoxLayout(tabLong);

        QLineEdit *l_ax = new QLineEdit; l_ax->setPlaceholderText("Ax");
        QLineEdit *l_ay = new QLineEdit; l_ay->setPlaceholderText("Ay");
        QLineEdit *l_bx = new QLineEdit; l_bx->setPlaceholderText("Bx");
        QLineEdit *l_by = new QLineEdit; l_by->setPlaceholderText("By");
        QLineEdit *l_px = new QLineEdit; l_px->setPlaceholderText("Px");
        QLineEdit *l_py = new QLineEdit; l_py->setPlaceholderText("Py");

        QHBoxLayout *l_row1 = new QHBoxLayout; l_row1->addWidget(new QLabel("A:")); l_row1->addWidget(l_ax); l_row1->addWidget(l_ay);
        QHBoxLayout *l_row2 = new QHBoxLayout; l_row2->addWidget(new QLabel("B:")); l_row2->addWidget(l_bx); l_row2->addWidget(l_by);
        QHBoxLayout *l_row3 = new QHBoxLayout; l_row3->addWidget(new QLabel("P:")); l_row3->addWidget(l_px); l_row3->addWidget(l_py);

        QPushButton *l_btnCalc = new QPushButton("Вычислить (длинная арифметика)");
        QPushButton *l_btnExample = new QPushButton("Загрузить пример (10^19)");
        QPushButton *l_btnBadInput = new QPushButton("Загрузить неверный ввод");

        QLabel *l_res = new QLabel("Результат длинной арифметики:");
        l_res->setStyleSheet("font-weight: bold; color: darkgreen;");
        l_res->setWordWrap(true);

        vLong->addLayout(l_row1);
        vLong->addLayout(l_row2);
        vLong->addLayout(l_row3);
        vLong->addWidget(l_btnCalc);
        vLong->addWidget(l_btnExample);
        vLong->addWidget(l_btnBadInput);
        vLong->addWidget(l_res);
        vLong->addStretch();

        tabs->addTab(tabDouble, "Обычный предикат");
        tabs->addTab(tabLong, "Длинная арифметика предикат");

        QObject::connect(d_btnCalc, &QPushButton::clicked, [=]{
            double ax = d_ax->text().toDouble();
            double ay = d_ay->text().toDouble();
            double bx = d_bx->text().toDouble();
            double by = d_by->text().toDouble();
            double px = d_px->text().toDouble();
            double py = d_py->text().toDouble();

            double t1 = (px - ax) * (by - ay);
            double t2 = (py - ay) * (bx - ax);
            double cross = t1 - t2;

            QString posStr;
            if (cross > 1e-9) posStr = "слева от прямой AB";
            else if (cross < -1e-9) posStr = "справа от прямой AB";
            else posStr = "НА ПРЯМОЙ (ОШИБКА: double потерял точность)";

            d_res->setText(QString("Векторное произведение: %1\nТочка P находится %2.").arg(cross, 0, 'g', 15).arg(posStr));
        });

        QObject::connect(d_btnExample, &QPushButton::clicked, [=]{
            d_ax->setText("10000000000000000000"); d_ay->setText("10000000000000000000");
            d_bx->setText("10000000000000000001"); d_by->setText("10000000000000000001");
            d_px->setText("20000000000000000000"); d_py->setText("20000000000000000001");
            d_btnCalc->click();
        });

        auto l_doCalc = [=](){
            if (l_ax->text().isEmpty() || l_ay->text().isEmpty() ||
                l_bx->text().isEmpty() || l_by->text().isEmpty() ||
                l_px->text().isEmpty() || l_py->text().isEmpty()) {
                l_res->setText("Заполните все поля!");
                return;
            }

            QRegularExpression rx("^[+-]?[0-9]*\\.?[0-9]*$");
            if (!rx.match(l_ax->text()).hasMatch() || !rx.match(l_ay->text()).hasMatch() ||
                !rx.match(l_bx->text()).hasMatch() || !rx.match(l_by->text()).hasMatch() ||
                !rx.match(l_px->text()).hasMatch() || !rx.match(l_py->text()).hasMatch())
            {
                l_res->setText("Ошибка ввода: используйте только цифры, знаки +/-, точку.");
                return;
            }

            QString t1 = mul(sub(l_px->text(), l_ax->text()), sub(l_by->text(), l_ay->text()));
            QString t2 = mul(sub(l_py->text(), l_ay->text()), sub(l_bx->text(), l_ax->text()));
            QString cross = sub(t1, t2);

            int sign = signOf(cross);
            QString posStr;
            if (sign > 0) posStr = "слева от прямой AB";
            else if (sign < 0) posStr = "справа от прямой AB";
            else posStr = "на прямой AB";

            l_res->setText(QString("Векторное произведение: %1\nТочка P находится %2.").arg(cross, posStr));
        };

        QObject::connect(l_btnCalc, &QPushButton::clicked, l_doCalc);

        QObject::connect(l_btnExample, &QPushButton::clicked, [=]{
            l_ax->setText("10000000000000000000"); l_ay->setText("10000000000000000000");
            l_bx->setText("10000000000000000001"); l_by->setText("10000000000000000001");
            l_px->setText("20000000000000000000"); l_py->setText("20000000000000000001");
            l_doCalc();
        });

        QObject::connect(l_btnBadInput, &QPushButton::clicked, [=]{
            l_ax->setText("abc"); l_ay->setText("1");
            l_bx->setText("2"); l_by->setText("2");
            l_px->setText("1"); l_py->setText("1");
            l_doCalc();
        });

        resize(800, 600);
    }
};

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    PredicateWindow w;
    w.show();
    return app.exec();
}
