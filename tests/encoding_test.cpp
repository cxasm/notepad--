#include <QtTest>
#include <QDragEnterEvent>
#include <QDropEvent>
#include <QMimeData>
#include <QTemporaryDir>
#include <QTextCodec>

#include "Encode.h"
#include "ccnotepad.h"
#include "doctypelistview.h"
#include "encodeconvert.h"
#include "nddsetting.h"
#include "styleset.h"

#ifdef Q_OS_WIN
bool s_isAdminAuth = false;
#endif

class EncodingTest : public QObject
{
	Q_OBJECT

private:
	QTemporaryDir settingsDir;
	QTextCodec* originalCodec = nullptr;

	const QString text = QString::fromUtf8(
		u8"Привет, мир! Ёё\r\nУкраїнська: Ґґ Єє Іі Її; Беларуская: Ўў; № € «» —\n");
	const QByteArray bytes = QByteArray::fromHex(
		"cff0e8e2e5f22c20ece8f02120a8b80d0ad3eaf0e0bfedf1fceae03a20a5b420"
		"aaba20b2b320afbf3b20c1e5ebe0f0f3f1eae0ff3a20a1a23b20b9208820abbb20970a");

	static QByteArray readFile(const QString& path)
	{
		QFile file(path);
		if (!file.open(QIODevice::ReadOnly))
			return QByteArray();
		return file.readAll();
	}

private slots:
	void initTestCase()
	{
		QVERIFY(settingsDir.isValid());
		QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, settingsDir.path());
		NddSetting::init();
		StyleSet::setSkin(0);
		DocTypeListView::initSupportFileTypes();
		originalCodec = QTextCodec::codecForLocale();
	}

	void cleanupTestCase()
	{
		QTextCodec::setCodecForLocale(originalCodec);
		NddSetting::close();
	}

	void windows1251Codec()
	{
		for (const QString& name : {QString("Windows-1251"), QString("windows-1251"), QString("CP1251")})
			QCOMPARE(Encode::getCodeByName(name), WINDOWS_1251);
		QCOMPARE(Encode::getCodeNameById(WINDOWS_1251), QString("Windows-1251"));
		QVERIFY(Encode::getEncodeStartFlagByte(WINDOWS_1251).isEmpty());

		QString decoded;
		QVERIFY(Encode::tranStrToUNICODE(WINDOWS_1251, bytes.constData(), bytes.size(), decoded));
		QCOMPARE(decoded, text);
		QTextCodec* codec = QTextCodec::codecForName(Encode::getQtCodecNameById(WINDOWS_1251).toLatin1());
		QVERIFY(codec);
		QCOMPARE(codec->fromUnicode(decoded), bytes);
	}

	void editorRoundTrip()
	{
		QTemporaryDir dir;
		QVERIFY(dir.isValid());
		const QString path = dir.filePath("cyrillic.txt");
		QFile file(path);
		QVERIFY(file.open(QIODevice::WriteOnly));
		QCOMPARE(file.write(text.toUtf8()), qint64(text.toUtf8().size()));
		file.close();

		CCNotePad editor(false);
		editor.quickshow();
		QVERIFY(editor.openFile(path));
		QCOMPARE(editor.getCurEditView()->text(), text);

		auto load = editor.findChild<QAction*>("actionWindows1251");
		auto convert = editor.findChild<QAction*>("actionToWindows1251");
		auto utf8 = editor.findChild<QAction*>("actionconvert_to_UTF8");
		QVERIFY(load);
		QVERIFY(convert);
		QVERIFY(utf8);
		convert->trigger();
		QVERIFY(load->isChecked());
		QCOMPARE(editor.getCurEditView()->property(Edit_Text_Code).toInt(), int(WINDOWS_1251));
		editor.slot_actionSaveFile_toggle(false);
		QCOMPARE(readFile(path), bytes);

		// Reload from disk using the menu action, edit and save in the same encoding.
		load->trigger();
		QCOMPARE(editor.getCurEditView()->text(), text);
		editor.getCurEditView()->append(QString::fromUtf8(u8"Я"));
		editor.slot_actionSaveFile_toggle(false);
		QCOMPARE(readFile(path), bytes + QByteArray::fromHex("df"));

		// Switching tabs must restore the checked encoding action.
		auto tabs = editor.findChild<QTabWidget*>("editTabWidget");
		QVERIFY(tabs);
		const int cyrillicTab = tabs->currentIndex();
		editor.slot_actionNewFile_toggle(true);
		QVERIFY(!load->isChecked());
		tabs->setCurrentIndex(cyrillicTab);
		QVERIFY(load->isChecked());

		utf8->trigger();
		editor.slot_actionSaveFile_toggle(false);
		QCOMPARE(readFile(path), (text + QString::fromUtf8(u8"Я")).toUtf8());
		QVERIFY(!load->isChecked());
	}

	void batchRoundTrip()
	{
		QTemporaryDir dir;
		QVERIFY(dir.isValid());
		const QString path = dir.filePath("batch.txt");
		QFile file(path);
		QVERIFY(file.open(QIODevice::WriteOnly));
		QCOMPARE(file.write(text.toUtf8()), qint64(text.toUtf8().size()));
		file.close();

		EncodeConvert converter;
		QMimeData mime;
		mime.setUrls({QUrl::fromLocalFile(dir.path())});
		QDragEnterEvent enter(QPoint(1, 1), Qt::CopyAction, &mime, Qt::LeftButton, Qt::NoModifier);
		QApplication::sendEvent(&converter, &enter);
		QVERIFY(enter.isAccepted());
		QDropEvent drop(QPointF(1, 1), Qt::CopyAction, &mime, Qt::LeftButton, Qt::NoModifier);
		QApplication::sendEvent(&converter, &drop);
		QVERIFY(drop.isAccepted());

		auto codes = converter.findChild<QComboBox*>("codeToComboBox");
		auto start = converter.findChild<QPushButton*>("startBt");
		QVERIFY(codes);
		QVERIFY(start);
		const int index = codes->findText("Windows-1251");
		QVERIFY(index >= 0);
		codes->setCurrentIndex(index);
		start->click();
		QCOMPARE(readFile(path), bytes);

		// Use the source encoding retained by the dialog after conversion.
		codes->setCurrentIndex(0);
		start->click();
		QCOMPARE(readFile(path), text.toUtf8());
	}
};

QTEST_MAIN(EncodingTest)
#include "encoding_test.moc"
