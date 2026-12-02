#include "mainwindow.h"
#include "ui_mainwindow.h"
#include <QDebug>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);

    aplicarEstilo();
    crearIndicadores();

    // Guardar la posicion original de los controles para poder centrarlos
    m_controles = ui->centralwidget->findChildren<QWidget *>(QString(), Qt::FindDirectChildrenOnly);
    for (QWidget *w : m_controles)
    {
        m_geomBase.append(w->geometry());
        m_bloque = m_bloque.united(w->geometry());
    }

    // Titulo grande
    m_titulo = new QLabel("Cinta transportadora", ui->centralwidget);
    m_titulo->setAlignment(Qt::AlignCenter);
    m_titulo->show();

    // Cartel con los integrantes, al costado
    m_integrantes = new QLabel("Integrantes\n\nMartina Anacondio\nSofia Feldman\nTomas Francisquez", ui->centralwidget);
    m_integrantes->setAlignment(Qt::AlignCenter);
    m_integrantes->show();

    // Cinta transportadora animada (arranca quieta hasta saber que la real funciona)
    m_cinta = new CintaWidget(ui->centralwidget);
    m_cinta->show();

    setMinimumSize(620, 470);
    resize(620, 470);
    reposicionar();
}

MainWindow::~MainWindow()
{
    cerrarPuerto();
    delete ui;
}

void MainWindow::resizeEvent(QResizeEvent *event)
{
    QMainWindow::resizeEvent(event);
    reposicionar();
}

// Ajusta titulo, controles y cinta de forma proporcional al tamano de la ventana
void MainWindow::reposicionar ()
{
    if (!m_titulo || !m_cinta || !m_integrantes || m_bloque.isEmpty())
        return;

    const int cw = ui->centralwidget->width();
    const int ch = ui->centralwidget->height();

    // escala general respecto del tamano base de la ventana (620 x 470)
    const double g = qMax(1.0, qMin(cw / 620.0, ch / 470.0));
    const int altoTitulo = qRound(50 * g);
    const int altoCinta  = qRound(80 * g);
    const int margen     = qRound(15 * g);

    // titulo: todo el ancho, arriba, con letra proporcional
    m_titulo->setStyleSheet(QString("font-size: %1pt; font-weight: bold; color: #2f3640; background: transparent;")
                            .arg(qRound(22 * g)));
    m_titulo->setGeometry(0, qRound(8 * g), cw, qRound(40 * g));

    // cinta: abajo, ancho completo (con margen) => queda centrada
    m_cinta->setGeometry(margen, ch - altoCinta - margen, cw - 2 * margen, altoCinta);

    // zona libre: entre el titulo y la cinta
    const int anchoCartel = qRound(150 * g);
    const int libreY0 = altoTitulo;
    const int libreH  = ch - altoCinta - margen - libreY0 - margen;

    // cartel de integrantes: columna a la derecha, centrado en vertical
    const int altoCartel = qMin(libreH, qRound(130 * g));
    m_integrantes->setGeometry(cw - margen - anchoCartel,
                               libreY0 + (libreH - altoCartel) / 2,
                               anchoCartel, altoCartel);
    m_integrantes->setStyleSheet(QString("font-size: %1pt; color: #2f3640; background: #f7f7f7;"
                                         "border: 1px solid #b5b5b5; border-radius: %2px;")
                                 .arg(qMax(9, qRound(10 * g))).arg(qRound(6 * g)));

    // controles: usan el resto del ancho, a la izquierda del cartel
    const int libreX0 = margen;
    const int libreW  = cw - 2 * margen - anchoCartel - margen;

    // escala de los controles: llenan la zona libre manteniendo proporcion
    const double s = qMax(0.5, qMin(libreW / double(m_bloque.width()),
                                    libreH / double(m_bloque.height())));
    const int ox = libreX0 + qRound((libreW - m_bloque.width()  * s) / 2.0);
    const int oy = libreY0 + qRound((libreH - m_bloque.height() * s) / 2.0);

    for (int i = 0; i < m_controles.size(); i++)
    {
        QWidget *w = m_controles[i];
        const QRect base = m_geomBase[i];
        w->setGeometry(ox + qRound((base.x() - m_bloque.x()) * s),
                       oy + qRound((base.y() - m_bloque.y()) * s),
                       qRound(base.width()  * s),
                       qRound(base.height() * s));
    }

    // letras proporcionales (solo se reaplica el estilo si cambia la escala)
    const int clave = qRound(s * 10);
    if (clave != m_claveEstilo)
    {
        m_claveEstilo = clave;
        aplicarEstilo(s);
    }
}

void MainWindow::Enumerar ()
{
    QList <QSerialPortInfo> ports = QSerialPortInfo::availablePorts();

    for (int i = 0; i < ports.size(); i++)
    {
        ui->comboBox_puertos->addItem(ports.at(i).portName(), ports.at(i).portName());
    }
    // Puertos virtuales para pruebas (socat)
    ui->comboBox_puertos->addItem("/dev/pts/1", "/dev/pts/1");
    ui->comboBox_puertos->addItem("/dev/pts/2", "/dev/pts/2");
}

/* ---------------------------------------------------------------------------
 *  Manejo del puerto
 * ------------------------------------------------------------------------- */
bool MainWindow::abrirPuerto (const QString &nombre)
{
    m_puerto = new QSerialPort (nombre, this);
    m_puerto->setBaudRate (QSerialPort::Baud9600);
    m_puerto->setDataBits (QSerialPort::Data8);
    m_puerto->setFlowControl (QSerialPort::NoFlowControl);
    m_puerto->setStopBits (QSerialPort::OneStop);
    m_puerto->setParity (QSerialPort::NoParity);

    if (!m_puerto->open (QIODevice::ReadWrite))
    {
        ui->test_3->setText("No se pudo abrir " + nombre + ":\n" + m_puerto->errorString());
        delete m_puerto;        // si no, quedaba un puerto cerrado "para siempre"
        m_puerto = nullptr;
        return false;
    }

    connect (m_puerto, &QSerialPort::readyRead,     this, &MainWindow::recibir_modo);
    connect (m_puerto, &QSerialPort::errorOccurred, this, &MainWindow::errorPuerto);

    m_rx.clear();
    m_estado = APAGADO;
    if (m_cinta)
        m_cinta->setFuncionando(false);
    ui->test_3->setText("Conectado a " + nombre);
    return true;
}

void MainWindow::cerrarPuerto (void)
{
    if (m_puerto)
    {
        if (m_puerto->isOpen())
            m_puerto->close();
        delete m_puerto;
        m_puerto = nullptr;
    }
    m_rx.clear();
    m_estado = APAGADO;
    if (m_cinta)
        m_cinta->setFuncionando(false);   // sin conexion no sabemos si la cinta anda: se frena la animacion
}

void MainWindow::errorPuerto (QSerialPort::SerialPortError error)
{
    // ResourceError: se desenchufo el cable/USB
    if (error == QSerialPort::ResourceError)
    {
        ui->test_3->setText("Se perdio la conexion con el puerto");
        // No se borra aca adentro (estamos dentro de una senal del propio puerto)
        QMetaObject::invokeMethod(this, [this]() { cerrarPuerto(); }, Qt::QueuedConnection);
    }
}

/* ---------------------------------------------------------------------------
 *  PC -> LPC: asignacion de colores a los servos
 * ------------------------------------------------------------------------- */
void MainWindow::on_pushButton_clicked()
{
    const QString portname = ui->comboBox_puertos->currentText();

    // Si el usuario cambio de puerto en el combo, cerrar el anterior y abrir el nuevo
    if (m_puerto && m_puerto->portName() != portname)
        cerrarPuerto();

    if (!m_puerto && !abrirPuerto(portname))
        return;

    // Solo se puede configurar con el equipo parado
    if (m_estado != APAGADO)
    {
        ui->test_4->setText("Reintentar, el equipo esta en marcha");
        return;
    }

    uint8_t servo_dat [2];
    servo_dat[0] = ui->comboBox->currentIndex();    // 0 = no seleccionar, 1 = rojo, 2 = verde, 3 = azul
    servo_dat[1] = ui->comboBox_2->currentIndex();

    const qint64 enviados = m_puerto->write (reinterpret_cast<const char *>(servo_dat), sizeof(servo_dat));
    m_puerto->flush();

    if (enviados == (qint64)sizeof(servo_dat))
        ui->test_4->setText(QString("Enviado: %1, %2").arg(servo_dat[0]).arg(servo_dat[1]));
    else
        ui->test_4->setText("No se pudo enviar la configuracion");
}

/* ---------------------------------------------------------------------------
 *  Interfaz
 * ------------------------------------------------------------------------- */

// Devuelve el color (hex) segun el indice del combo: 0=ninguno, 1=rojo, 2=verde, 3=azul
static QString colorDeIndice (int indice)
{
    switch (indice)
    {
        case 1:  return "#e53935"; // rojo
        case 2:  return "#43a047"; // verde
        case 3:  return "#1e88e5"; // azul
        default: return "#d0d0d0"; // sin seleccion (gris)
    }
}

void MainWindow::pintarCuadro (QLabel *cuadro, int indice)
{
    cuadro->setStyleSheet(QString("background-color: %1;"
                                  "border: 1px solid #777;"
                                  "border-radius: 4px;").arg(colorDeIndice(indice)));
}

void MainWindow::aplicarEstilo (double escala)
{
    const int fuente = qMax(8, qRound(9 * escala));
    const int fuenteLabel = qMax(9, qRound(10 * escala));
    const int radio = qRound(4 * escala);
    const int padV = qRound(2 * escala);
    const int padH = qRound(6 * escala);

    setStyleSheet(QString(
        "QMainWindow, QWidget#centralwidget { background-color: #e9e9e9; }"
        "QLabel { color: #333; font-size: %1pt; background: transparent; }"
        "QComboBox { background: #f7f7f7; border: 1px solid #b5b5b5; font-size: %2pt;"
        "            border-radius: %3px; padding: %4px %5px; }"
        "QComboBox:hover { border: 1px solid #888; }"
        "QTextEdit { background: #f7f7f7; border: 1px solid #b5b5b5; font-size: %2pt;"
        "            border-radius: %3px; }"
        "QPushButton { background: #cfd4d9; border: 1px solid #a0a6ac; font-size: %2pt;"
        "              border-radius: %3px; padding: %4px %5px; }"
        "QPushButton:hover { background: #dde1e5; }"
        "QPushButton:pressed { background: #bfc4c9; }"
    ).arg(fuenteLabel).arg(fuente).arg(radio).arg(padV).arg(padH));
}

void MainWindow::crearIndicadores ()
{
    // --- Cuadros que cambian de color al elegir en los combos ---
    m_cuadroSel1 = new QLabel(ui->centralwidget);
    m_cuadroSel1->setGeometry(220, 50, 22, 22);
    m_cuadroSel2 = new QLabel(ui->centralwidget);
    m_cuadroSel2->setGeometry(220, 130, 22, 22);
    pintarCuadro(m_cuadroSel1, ui->comboBox->currentIndex());
    pintarCuadro(m_cuadroSel2, ui->comboBox_2->currentIndex());
    m_cuadroSel1->show();
    m_cuadroSel2->show();

    connect(ui->comboBox, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, [this](int i){ pintarCuadro(m_cuadroSel1, i); });
    connect(ui->comboBox_2, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, [this](int i){ pintarCuadro(m_cuadroSel2, i); });

    // --- Cantidad de cajas por color, con su cuadrito al lado ---
    ui->test_2->hide();   // lo reemplazan estos indicadores
    const char *nombres[3] = {"Rojo", "Verde", "Azul"};
    for (int i = 0; i < 3; i++)
    {
        m_cuadroCant[i] = new QLabel(ui->centralwidget);
        m_cuadroCant[i]->setGeometry(160, 215 + i * 28, 20, 20);
        pintarCuadro(m_cuadroCant[i], i + 1);
        m_cuadroCant[i]->show();

        m_textoCant[i] = new QLabel(QString("%1: 0").arg(nombres[i]), ui->centralwidget);
        m_textoCant[i]->setGeometry(186, 215 + i * 28, 80, 20);
        m_textoCant[i]->show();
    }
}

/* ---------------------------------------------------------------------------
 *  LPC -> PC: recepcion
 * ------------------------------------------------------------------------- */
void MainWindow::recibir_modo (void)
{
    if (!m_puerto)
        return;

    // Se acumula todo lo que llegue: los bytes pueden venir cortados o pegados
    m_rx.append(m_puerto->readAll());
    procesarBuffer();
}

void MainWindow::procesarBuffer (void)
{
    while (!m_rx.isEmpty())
    {
        const uint8_t cabecera = static_cast<uint8_t>(m_rx.at(0));

        if (cabecera == PROTO_ARRANQUE)
        {
            // Trama de 1 byte: el equipo arranco
            m_rx.remove(0, 1);
            m_estado = ENCENDIDO;
            if (m_cinta)
                m_cinta->setFuncionando(true);      // la cinta real funciona -> se anima
            ui->test_1->setText("Equipo en marcha");
        }
        else if (cabecera == PROTO_FINAL)
        {
            // Trama de 4 bytes: [0, rojas, verdes, azules]
            if (m_rx.size() < 4)
                return;                 // falta el resto, esperar el proximo readyRead

            const int cantidades[3] = {
                static_cast<uint8_t>(m_rx.at(1)),
                static_cast<uint8_t>(m_rx.at(2)),
                static_cast<uint8_t>(m_rx.at(3))
            };
            m_rx.remove(0, 4);

            m_estado = APAGADO;
            if (m_cinta)
                m_cinta->setFuncionando(false);     // la cinta real se detuvo
            ui->test_1->setText("Equipo detenido");

            const char *nombres[3] = {"Rojo", "Verde", "Azul"};
            for (int i = 0; i < 3; i++)
                m_textoCant[i]->setText(QString("%1: %2").arg(nombres[i]).arg(cantidades[i]));

            qDebug() << "Cajas -> rojas:" << cantidades[0] << "verdes:" << cantidades[1] << "azules:" << cantidades[2];
        }
        else
        {
            // Byte desconocido: se descarta para volver a sincronizar con la proxima trama
            qDebug() << "Byte descartado:" << cabecera;
            m_rx.remove(0, 1);
        }
    }
}
