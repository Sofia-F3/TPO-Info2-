#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QtSerialPort>
#include <QSerialPortInfo>
#include <QByteArray>
#include <QLabel>
#include <QWidget>
#include <QPainter>
#include <QTimer>
#include <QPainterPath>
#include <cmath>

// Widget que dibuja una cinta transportadora animada (rodillos girando y cajas avanzando)
class CintaWidget : public QWidget
{
public:
    explicit CintaWidget(QWidget *parent = nullptr) : QWidget(parent), m_fase(0)
    {
        m_timer = new QTimer(this);
        connect(m_timer, &QTimer::timeout, this, [this]() { m_fase += 2; update(); });
        // arranca detenida: el timer solo corre si la cinta real esta funcionando
    }

    // true = la cinta real funciona -> se anima; false = queda quieta
    void setFuncionando(bool funcionando)
    {
        if (funcionando && !m_timer->isActive())
            m_timer->start(30);
        else if (!funcionando && m_timer->isActive())
            m_timer->stop();
    }

protected:
    void paintEvent(QPaintEvent *) override
    {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);

        // se dibuja pensando en una altura de 80 px y se escala al alto real
        const double k = height() / 80.0;
        p.scale(k, k);

        const int w = qRound(width() / k);
        const int radio = 16;
        const int cy = 52;                       // centro vertical de los rodillos
        const QRect cinta(radio, cy - radio, w - 2 * radio, 2 * radio);

        // patas
        p.setPen(Qt::NoPen);
        p.setBrush(QColor("#6b7178"));
        p.drawRect(radio + 10, cy + radio, 8, 14);
        p.drawRect(w - radio - 18, cy + radio, 8, 14);

        // cuerpo de la cinta + franjas que se desplazan
        p.save();
        QPainterPath clip;
        clip.addRoundedRect(cinta, radio, radio);
        p.setClipPath(clip);
        p.fillRect(cinta, QColor("#4a4f55"));
        p.setPen(QPen(QColor("#6b7178"), 3));
        const int paso = 24;
        for (int x = cinta.left() - paso + (m_fase % paso); x < cinta.right(); x += paso)
            p.drawLine(x, cinta.top(), x, cinta.bottom());
        p.restore();

        // rodillos con rayas que giran
        for (int cx : {cinta.left() + 2, cinta.right() - 2})
        {
            p.setPen(QPen(QColor("#2f3338"), 2));
            p.setBrush(QColor("#8a9097"));
            p.drawEllipse(QPoint(cx, cy), radio - 4, radio - 4);
            p.setPen(QPen(QColor("#2f3338"), 2));
            const double ang = m_fase * 0.12;
            for (int k = 0; k < 3; k++)
            {
                const double a = ang + k * 3.14159265358979 / 3.0;
                const QPointF d(std::cos(a) * (radio - 5), std::sin(a) * (radio - 5));
                p.drawLine(QPointF(cx, cy) - d, QPointF(cx, cy) + d);
            }
        }

        // cajas rojo / verde / azul avanzando sobre la cinta
        const QColor colores[3] = {QColor("#e53935"), QColor("#43a047"), QColor("#1e88e5")};
        const int lado = 30;
        const int recorrido = cinta.width() + lado;
        const int separacion = recorrido / 3;
        for (int k = 0; k < 3; k++)
        {
            const int x = cinta.left() - lado + (m_fase + k * separacion) % recorrido;
            const QRect caja(x, cinta.top() - lado + 2, lado, lado);
            p.setPen(QPen(colores[k].darker(140), 2));
            p.setBrush(colores[k]);
            p.drawRoundedRect(caja, 3, 3);
            p.setPen(QPen(colores[k].darker(140), 1));
            p.drawLine(caja.center().x(), caja.top(), caja.center().x(), caja.bottom());
        }
    }

private:
    int m_fase;
    QTimer *m_timer;
};

QT_BEGIN_NAMESPACE
namespace Ui {
class MainWindow;
}
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    void Enumerar (void);
    ~MainWindow() override;

protected:
    void resizeEvent(QResizeEvent *event) override;

private slots:
    void on_pushButton_clicked();
    void recibir_modo (void);
    void errorPuerto (QSerialPort::SerialPortError error);

private:
    /*
     * Protocolo LPC845 -> PC
     *   [PROTO_ARRANQUE]                      (1 byte)  : el equipo se puso en marcha
     *   [PROTO_FINAL, rojas, verdes, azules]  (4 bytes) : el equipo se paro, con el conteo
     * Protocolo PC -> LPC845
     *   [servo0_color, servo1_color]          (2 bytes) : 0 = no seleccionar, 1 = rojo, 2 = verde, 3 = azul
     */
    enum proto_t   { PROTO_FINAL = 0, PROTO_ARRANQUE = 1 };
    enum estado_t  { APAGADO = 0, ENCENDIDO = 1 };

    // --- comunicacion ---
    bool abrirPuerto (const QString &nombre);
    void cerrarPuerto (void);
    void procesarBuffer (void);

    // --- interfaz ---
    void aplicarEstilo (double escala = 1.0);
    void crearIndicadores ();
    void pintarCuadro (QLabel *cuadro, int indice);
    void reposicionar ();

    int m_claveEstilo = 10;          // escala actual del estilo (x10), para no repetir trabajo
    QLabel *m_titulo = nullptr;
    QLabel *m_integrantes = nullptr;   // cartel con los nombres, al costado
    CintaWidget *m_cinta = nullptr;
    QRect m_bloque;                  // rectangulo que ocupan los controles originales
    QList<QWidget *> m_controles;    // controles que se centran
    QList<QRect> m_geomBase;         // su geometria original

    QLabel *m_cuadroSel1 = nullptr;                          // cuadro de color junto al comboBox
    QLabel *m_cuadroSel2 = nullptr;                          // cuadro de color junto al comboBox_2
    QLabel *m_cuadroCant[3] = {nullptr, nullptr, nullptr};   // cuadro de color junto a cada cantidad
    QLabel *m_textoCant[3]  = {nullptr, nullptr, nullptr};   // "Rojo: N", "Verde: N", "Azul: N"

    Ui::MainWindow *ui;
    QSerialPort *m_puerto = nullptr;
    QByteArray   m_rx;                 // acumula lo recibido hasta tener una trama completa
    uint8_t      m_estado = APAGADO;   // estado del equipo segun lo ultimo que informo el LPC
};

#endif // MAINWINDOW_H
