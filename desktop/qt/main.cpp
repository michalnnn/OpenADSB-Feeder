#include "openadsb/receiver_pipeline.hpp"
#include "openadsb/station_location.hpp"

#include <QApplication>
#include <QAbstractItemView>
#include <QByteArray>
#include <QColor>
#include <QComboBox>
#include <QFile>
#include <QFileDialog>
#include <QFormLayout>
#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QMainWindow>
#include <QPainter>
#include <QPaintEvent>
#include <QPointF>
#include <QPushButton>
#include <QRectF>
#include <QStackedWidget>
#include <QStringList>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QTimer>
#include <QVBoxLayout>
#include <QWidget>

#include <algorithm>
#include <cstdint>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace {

QLabel* bodyText(const QString& text, QWidget* parent = nullptr) {
    auto* label = new QLabel(text, parent);
    label->setObjectName("bodyText");
    label->setWordWrap(true);
    return label;
}

QFrame* statusCard(const QString& title, const QString& value, QWidget* parent = nullptr) {
    auto* card = new QFrame(parent);
    card->setObjectName("statusCard");
    auto* layout = new QVBoxLayout(card);
    auto* title_label = bodyText(title, card);
    title_label->setObjectName("cardTitle");
    auto* value_label = new QLabel(value, card);
    value_label->setObjectName("cardValue");
    layout->addWidget(title_label);
    layout->addWidget(value_label);
    return card;
}

class PositionPlot final : public QWidget {
public:
    explicit PositionPlot(QWidget* parent = nullptr) : QWidget(parent) {
        setMinimumSize(420, 320);
    }

    void setAircraft(std::vector<openadsb::AircraftState> aircraft) {
        aircraft_ = std::move(aircraft);
        update();
    }

protected:
    void paintEvent(QPaintEvent*) override {
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing, true);
        painter.fillRect(rect(), QColor("#131c27"));
        const QRectF plot = QRectF(rect()).adjusted(42.0, 20.0, -20.0, -34.0);
        painter.setPen(QPen(QColor("#344354"), 1.0));
        painter.drawRect(plot);
        for (int longitude = -120; longitude <= 120; longitude += 60) {
            const auto x = plot.left() + (static_cast<double>(longitude + 180) / 360.0) * plot.width();
            painter.setPen(QPen(QColor("#283544"), 1.0, Qt::DotLine));
            painter.drawLine(QPointF(x, plot.top()), QPointF(x, plot.bottom()));
            painter.setPen(QColor("#8fa0b3"));
            painter.drawText(QRectF(x - 26.0, plot.bottom() + 5.0, 52.0, 20.0), Qt::AlignCenter,
                             QString::number(longitude) + QChar(0x00B0));
        }
        for (int latitude = -60; latitude <= 60; latitude += 30) {
            const auto y = plot.top() + (static_cast<double>(90 - latitude) / 180.0) * plot.height();
            painter.setPen(QPen(QColor("#283544"), 1.0, Qt::DotLine));
            painter.drawLine(QPointF(plot.left(), y), QPointF(plot.right(), y));
            painter.setPen(QColor("#8fa0b3"));
            painter.drawText(QRectF(0.0, y - 10.0, 38.0, 20.0), Qt::AlignRight | Qt::AlignVCenter,
                             QString::number(latitude) + QChar(0x00B0));
        }

        std::size_t plotted = 0;
        painter.setPen(QPen(QColor("#07111b"), 1.0));
        painter.setBrush(QColor("#40d9b3"));
        for (const auto& aircraft : aircraft_) {
            if (!aircraft.position) {
                continue;
            }
            const auto x = plot.left() + ((aircraft.position->longitude_degrees + 180.0) / 360.0) * plot.width();
            const auto y = plot.top() + ((90.0 - aircraft.position->latitude_degrees) / 180.0) * plot.height();
            painter.drawEllipse(QPointF(x, y), 5.0, 5.0);
            painter.setPen(QColor("#dce7f3"));
            const auto label = aircraft.callsign
                ? QString::fromStdString(*aircraft.callsign)
                : QString("%1").arg(aircraft.icao_address, 6, 16, QLatin1Char('0')).toUpper();
            painter.drawText(QPointF(x + 8.0, y - 6.0), label);
            painter.setPen(QPen(QColor("#07111b"), 1.0));
            painter.setBrush(QColor("#40d9b3"));
            ++plotted;
        }
        if (plotted == 0) {
            painter.setPen(QColor("#aab6c5"));
            painter.drawText(plot, Qt::AlignCenter, "No decoded aircraft positions");
        }
    }

private:
    std::vector<openadsb::AircraftState> aircraft_;
};

class MainWindow final : public QMainWindow {
public:
    MainWindow() {
        setWindowTitle("OpenADSB Feeder");
        resize(1180, 760);

        auto* shell = new QWidget(this);
        auto* shell_layout = new QHBoxLayout(shell);
        shell_layout->setContentsMargins(0, 0, 0, 0);
        shell_layout->setSpacing(0);

        auto* sidebar = new QWidget(shell);
        sidebar->setObjectName("sidebar");
        sidebar->setFixedWidth(220);
        auto* sidebar_layout = new QVBoxLayout(sidebar);
        sidebar_layout->setContentsMargins(18, 24, 18, 18);
        sidebar_layout->setSpacing(8);
        auto* brand = new QLabel("OpenADSB\nFeeder", sidebar);
        brand->setObjectName("brand");
        sidebar_layout->addWidget(brand);
        sidebar_layout->addSpacing(20);

        pages_ = new QStackedWidget(shell);
        pages_->addWidget(makeDashboardPage());
        pages_->addWidget(makeAircraftPage());
        pages_->addWidget(makeAircraftDetailPage());
        pages_->addWidget(makeMapPage());
        pages_->addWidget(makeSdrPage());
        pages_->addWidget(makeStationPage());
        pages_->addWidget(makeDiagnosticsPage());

        const QStringList names{"Dashboard", "Aircraft", "Aircraft detail", "Map", "SDR", "Station", "Diagnostics"};
        for (int index = 0; index < names.size(); ++index) {
            auto* button = new QPushButton(names[index], sidebar);
            button->setObjectName("navButton");
            button->setCursor(Qt::PointingHandCursor);
            sidebar_layout->addWidget(button);
            connect(button, &QPushButton::clicked, this, [this, index] {
                pages_->setCurrentIndex(index);
            });
        }
        sidebar_layout->addStretch(1);
        sidebar_layout->addWidget(bodyText("Local desktop preview", sidebar));

        shell_layout->addWidget(sidebar);
        shell_layout->addWidget(pages_, 1);
        setCentralWidget(shell);
        setStyleSheet(R"(
            QMainWindow, QWidget { background: #10151d; color: #e7edf5; font-family: "Segoe UI", sans-serif; }
            #sidebar { background: #171e28; border-right: 1px solid #293341; }
            #brand { color: #f5f8fc; font-size: 22px; font-weight: 700; }
            #navButton { text-align: left; padding: 11px 13px; border: 0; border-radius: 7px; color: #b9c4d2; background: transparent; }
            #navButton:hover { background: #222d3b; color: #ffffff; }
            #pageHeading { font-size: 25px; font-weight: 650; color: #f5f8fc; }
            #bodyText { color: #aab6c5; font-size: 14px; }
            #statusCard { background: #19222e; border: 1px solid #293747; border-radius: 10px; }
            #cardTitle { color: #aab6c5; font-size: 13px; }
            #cardValue { color: #f5f8fc; font-size: 20px; font-weight: 600; }
            QLineEdit, QComboBox, QTableWidget { background: #151d27; border: 1px solid #334153; border-radius: 5px; padding: 7px; color: #e7edf5; }
            QHeaderView::section { background: #202b38; color: #cbd5e1; border: 0; padding: 7px; }
            QPushButton#actionButton { background: #2676d2; color: white; border: 0; border-radius: 6px; padding: 9px 14px; }
        )");

        capture_timer_ = new QTimer(this);
        capture_timer_->setInterval(1);
        connect(capture_timer_, &QTimer::timeout, this, [this] { processNextCaptureChunk(); });
    }

private:
    QWidget* page(const QString& title) {
        auto* container = new QWidget;
        auto* layout = new QVBoxLayout(container);
        layout->setContentsMargins(32, 28, 32, 28);
        layout->setSpacing(16);
        auto* title_label = new QLabel(title, container);
        title_label->setObjectName("pageHeading");
        layout->addWidget(title_label);
        return container;
    }

    QWidget* makeDashboardPage() {
        auto* container = page("Receiver dashboard");
        auto* layout = qobject_cast<QVBoxLayout*>(container->layout());
        layout->addWidget(bodyText("Receiver control and live aircraft data will appear here when an SDR backend is available.", container));
        auto* cards = new QGridLayout;
        auto* receiver_card = statusCard("Receiver", "Stopped", container);
        dashboard_receiver_value_ = receiver_card->findChild<QLabel*>("cardValue");
        cards->addWidget(receiver_card, 0, 0);
        auto* aircraft_card = statusCard("Aircraft tracked", "0", container);
        dashboard_aircraft_value_ = aircraft_card->findChild<QLabel*>("cardValue");
        cards->addWidget(aircraft_card, 0, 1);
        auto* station_card = statusCard("Station", "Not configured", container);
        dashboard_station_value_ = station_card->findChild<QLabel*>("cardValue");
        cards->addWidget(station_card, 0, 2);
        layout->addLayout(cards);
        layout->addStretch(1);
        layout->addWidget(bodyText("No live telemetry is shown. Capture-file decoding is labeled separately from receiver status.", container));
        return container;
    }

    QWidget* makeAircraftPage() {
        auto* container = page("Aircraft");
        auto* layout = qobject_cast<QVBoxLayout*>(container->layout());
        layout->addWidget(bodyText("Aircraft appear after CRC-valid messages enter the shared tracker.", container));
        aircraft_table_ = new QTableWidget(0, 5, container);
        aircraft_table_->setHorizontalHeaderLabels({"ICAO", "Callsign", "Altitude (ft)", "Latitude", "Longitude"});
        aircraft_table_->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
        aircraft_table_->verticalHeader()->setVisible(false);
        aircraft_table_->setEditTriggers(QAbstractItemView::NoEditTriggers);
        aircraft_table_->setSelectionBehavior(QAbstractItemView::SelectRows);
        layout->addWidget(aircraft_table_, 1);
        aircraft_empty_state_ = bodyText("No aircraft received.", container);
        layout->addWidget(aircraft_empty_state_);
        connect(aircraft_table_, &QTableWidget::cellClicked, this, [this](int row, int) {
            const auto* address_item = aircraft_table_->item(row, 0);
            if (address_item) {
                bool ok = false;
                const auto address = address_item->text().toUInt(&ok, 16);
                if (ok) {
                    showAircraftDetail(address);
                }
            }
            pages_->setCurrentIndex(2);
        });
        return container;
    }

    QWidget* makeAircraftDetailPage() {
        auto* container = page("Aircraft detail");
        auto* layout = qobject_cast<QVBoxLayout*>(container->layout());
        aircraft_detail_ = bodyText("Select an aircraft from the list to inspect its latest decoded fields.", container);
        layout->addWidget(aircraft_detail_);
        layout->addStretch(1);
        return container;
    }

    void showAircraftDetail(std::uint32_t icao_address) {
        const auto snapshot = pipeline_.aircraftSnapshot();
        const auto iterator = std::find_if(snapshot.begin(), snapshot.end(), [icao_address](const auto& aircraft) {
            return aircraft.icao_address == icao_address;
        });
        if (iterator == snapshot.end()) {
            aircraft_detail_->setText("No tracker record exists for this address.");
            return;
        }
        const auto& aircraft = *iterator;
        QString detail = QString("ICAO: %1\nValid messages: %2\nCapture offset: %3 ms")
            .arg(aircraft.icao_address, 6, 16, QLatin1Char('0'))
            .arg(static_cast<qulonglong>(aircraft.valid_message_count))
            .arg(static_cast<qulonglong>(aircraft.last_seen_ms));
        detail += QString("\nCallsign: %1").arg(aircraft.callsign
            ? QString::fromStdString(*aircraft.callsign) : QString("Unavailable"));
        detail += QString("\nBarometric altitude: %1").arg(aircraft.barometric_altitude_feet
            ? QString::number(*aircraft.barometric_altitude_feet) + " ft" : QString("Unavailable"));
        if (aircraft.position) {
            detail += QString("\nPosition: %1, %2")
                .arg(aircraft.position->latitude_degrees, 0, 'f', 6)
                .arg(aircraft.position->longitude_degrees, 0, 'f', 6);
        } else {
            detail += "\nPosition: Unavailable";
        }
        aircraft_detail_->setText(detail);
    }

    QWidget* makeMapPage() {
        auto* container = page("Map");
        auto* layout = qobject_cast<QVBoxLayout*>(container->layout());
        layout->addWidget(bodyText("Decoded aircraft positions on a latitude/longitude grid. No geographic map tiles are loaded.", container));
        map_plot_ = new PositionPlot(container);
        layout->addWidget(map_plot_, 1);
        return container;
    }

    QWidget* makeSdrPage() {
        auto* container = page("SDR configuration");
        auto* layout = qobject_cast<QVBoxLayout*>(container->layout());
        auto* form = new QFormLayout;
        auto* backend = new QComboBox(container);
        backend->addItem("No SDR backend available");
        backend->setEnabled(false);
        form->addRow("Backend", backend);
        auto* frequency = new QLineEdit("1090000000", container);
        frequency->setReadOnly(true);
        form->addRow("Planned target frequency (Hz)", frequency);
        layout->addLayout(form);
        layout->addWidget(bodyText("No device discovery or hardware backend is available. You can replay a raw unsigned 8-bit interleaved I/Q capture at 2 MS/s; this does not open or simulate an SDR.", container));
        auto* load_capture = new QPushButton("Open unsigned 8-bit IQ capture", container);
        load_capture->setObjectName("actionButton");
        layout->addWidget(load_capture, 0, Qt::AlignLeft);
        capture_status_ = bodyText("No IQ capture loaded.", container);
        layout->addWidget(capture_status_);
        connect(load_capture, &QPushButton::clicked, this, [this] { openCapture(); });
        layout->addStretch(1);
        return container;
    }

    void openCapture() {
        const auto path = QFileDialog::getOpenFileName(
            this, "Open raw IQ capture", {}, "Raw unsigned 8-bit IQ (*.u8 *.iq *.bin);;All files (*)");
        if (path.isEmpty()) {
            return;
        }
        if (capture_timer_->isActive()) {
            capture_timer_->stop();
        }
        if (capture_file_) {
            capture_file_->close();
            capture_file_->deleteLater();
            capture_file_ = nullptr;
        }
        capture_file_ = new QFile(path, this);
        if (!capture_file_->open(QIODevice::ReadOnly)) {
            capture_status_->setText("Could not open the selected capture file.");
            capture_file_->deleteLater();
            capture_file_ = nullptr;
            return;
        }
        if (capture_file_->size() == 0) {
            pipeline_.clear();
            capture_sample_count_ = 0;
            capture_frame_count_ = 0;
            capture_status_->setText("The selected capture file is empty.");
            updateReceiverViews("Empty capture");
            capture_file_->close();
            capture_file_->deleteLater();
            capture_file_ = nullptr;
            return;
        }

        pipeline_.clear();
        capture_sample_count_ = 0;
        capture_frame_count_ = 0;
        capture_status_->setText("Reading capture in small blocks; no SDR hardware is used.");
        capture_timer_->start();
    }

    void processNextCaptureChunk() {
        if (!capture_file_) {
            capture_timer_->stop();
            return;
        }
        const QByteArray bytes = capture_file_->read(64 * 1024);
        if (bytes.isEmpty()) {
            capture_timer_->stop();
            const bool failed = capture_file_->error() != QFileDevice::NoError;
            capture_file_->close();
            capture_file_->deleteLater();
            capture_file_ = nullptr;
            if (failed) {
                capture_status_->setText("Capture read failed; decoded data shown so far is retained.");
                updateReceiverViews("File replay stopped on a read error");
                return;
            }
            capture_status_->setText(QString("Processed %1 IQ samples; %2 CRC-valid DF17 frames; no SDR hardware was used.")
                .arg(static_cast<qulonglong>(capture_sample_count_))
                .arg(static_cast<qulonglong>(capture_frame_count_)));
            updateReceiverViews("File replay complete");
            return;
        }

        const auto* begin = reinterpret_cast<const std::uint8_t*>(bytes.constData());
        std::vector<std::uint8_t> block(begin, begin + bytes.size());
        const auto result = pipeline_.processUnsigned8BitIqBlock(block, capture_sample_count_);
        if (result.input_status != openadsb::IqInputStatus::Accepted) {
            capture_timer_->stop();
            capture_file_->close();
            capture_file_->deleteLater();
            capture_file_ = nullptr;
            capture_status_->setText("Capture contains an incomplete or invalid I/Q sample pair.");
            updateReceiverViews("File replay stopped on invalid IQ");
            return;
        }
        capture_frame_count_ += result.frames.size();
        capture_sample_count_ += static_cast<std::uint64_t>(block.size() / 2U);
    }

    void updateReceiverViews(const QString& receiver_status) {
        const auto aircraft = pipeline_.aircraftSnapshot();
        aircraft_table_->setRowCount(static_cast<int>(aircraft.size()));
        for (std::size_t index = 0; index < aircraft.size(); ++index) {
            const auto& record = aircraft[index];
            aircraft_table_->setItem(static_cast<int>(index), 0,
                new QTableWidgetItem(QString("%1").arg(record.icao_address, 6, 16, QLatin1Char('0')).toUpper()));
            aircraft_table_->setItem(static_cast<int>(index), 1,
                new QTableWidgetItem(record.callsign ? QString::fromStdString(*record.callsign) : QString("—")));
            aircraft_table_->setItem(static_cast<int>(index), 2,
                new QTableWidgetItem(record.barometric_altitude_feet
                    ? QString::number(*record.barometric_altitude_feet) : QString("—")));
            aircraft_table_->setItem(static_cast<int>(index), 3,
                new QTableWidgetItem(record.position
                    ? QString::number(record.position->latitude_degrees, 'f', 5) : QString("—")));
            aircraft_table_->setItem(static_cast<int>(index), 4,
                new QTableWidgetItem(record.position
                    ? QString::number(record.position->longitude_degrees, 'f', 5) : QString("—")));
        }
        aircraft_empty_state_->setText(aircraft.empty()
            ? "No aircraft decoded from this input."
            : "Showing decoded aircraft from the loaded capture.");
        if (dashboard_receiver_value_) {
            dashboard_receiver_value_->setText(receiver_status);
        }
        if (dashboard_aircraft_value_) {
            dashboard_aircraft_value_->setText(QString::number(static_cast<qulonglong>(aircraft.size())));
        }
        if (map_plot_) {
            map_plot_->setAircraft(aircraft);
        }
    }

    QWidget* makeStationPage() {
        auto* container = page("Station configuration");
        auto* layout = qobject_cast<QVBoxLayout*>(container->layout());
        auto* form = new QFormLayout;
        station_name_ = new QLineEdit(container);
        latitude_ = new QLineEdit(container);
        longitude_ = new QLineEdit(container);
        altitude_ = new QLineEdit(container);
        form->addRow("Name", station_name_);
        form->addRow("Latitude", latitude_);
        form->addRow("Longitude", longitude_);
        form->addRow("Altitude (m, optional)", altitude_);
        layout->addLayout(form);
        auto* apply = new QPushButton("Validate and use for this session", container);
        apply->setObjectName("actionButton");
        layout->addWidget(apply, 0, Qt::AlignLeft);
        station_status_ = bodyText("Station is not configured.", container);
        layout->addWidget(station_status_);
        layout->addWidget(bodyText("The validated station is kept in memory only. Desktop persistence is not implemented.", container));
        layout->addStretch(1);
        connect(apply, &QPushButton::clicked, this, [this] { applyStation(); });
        return container;
    }

    QWidget* makeDiagnosticsPage() {
        auto* container = page("Diagnostics");
        auto* layout = qobject_cast<QVBoxLayout*>(container->layout());
        layout->addWidget(bodyText("Core tracker entries: " + QString::number(
            static_cast<qulonglong>(pipeline_.aircraftSnapshot().size())), container));
        layout->addWidget(bodyText("IQ decoder input: 2 MS/s complex samples. Raw capture replay is available; live hardware capture is not.", container));
        layout->addWidget(bodyText("Build and device diagnostics are unavailable until this Qt target is compiled and an SDR backend exists.", container));
        layout->addStretch(1);
        return container;
    }

    void applyStation() {
        bool latitude_ok = false;
        bool longitude_ok = false;
        bool altitude_ok = true;
        const double latitude_value = latitude_->text().toDouble(&latitude_ok);
        const double longitude_value = longitude_->text().toDouble(&longitude_ok);
        std::optional<double> altitude_value;
        if (!altitude_->text().trimmed().isEmpty()) {
            const double parsed_altitude = altitude_->text().toDouble(&altitude_ok);
            if (altitude_ok) {
                altitude_value = parsed_altitude;
            }
        }
        if (!latitude_ok || !longitude_ok || !altitude_ok) {
            station_status_->setText("Enter valid numeric coordinates and optional altitude.");
            return;
        }

        openadsb::StationLocation candidate;
        candidate.name = station_name_->text().trimmed().toStdString();
        candidate.coordinates = {latitude_value, longitude_value, altitude_value};
        candidate.source = openadsb::LocationSource::Manual;
        candidate.user_verified = true;
        if (const auto error = openadsb::validate(candidate)) {
            station_status_->setText(QString("Station values are invalid (validation code %1).")
                .arg(static_cast<int>(*error)));
            return;
        }
        if (candidate.name.empty()) {
            station_status_->setText("Enter a station name.");
            return;
        }
        station_ = candidate;
        station_status_->setText("Station validated and held in memory for this session.");
        if (dashboard_station_value_) {
            dashboard_station_value_->setText(QString::fromStdString(candidate.name));
        }
    }

    QStackedWidget* pages_{};
    QTableWidget* aircraft_table_{};
    QLabel* aircraft_detail_{};
    QLabel* aircraft_empty_state_{};
    QLabel* capture_status_{};
    QLabel* dashboard_receiver_value_{};
    QLabel* dashboard_aircraft_value_{};
    QLabel* dashboard_station_value_{};
    PositionPlot* map_plot_{};
    QLineEdit* station_name_{};
    QLineEdit* latitude_{};
    QLineEdit* longitude_{};
    QLineEdit* altitude_{};
    QLabel* station_status_{};
    QTimer* capture_timer_{};
    QFile* capture_file_{};
    std::uint64_t capture_sample_count_{};
    std::size_t capture_frame_count_{};
    openadsb::ReceiverPipeline pipeline_;
    std::optional<openadsb::StationLocation> station_;
};

} // namespace

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    MainWindow window;
    window.show();
    return app.exec();
}
