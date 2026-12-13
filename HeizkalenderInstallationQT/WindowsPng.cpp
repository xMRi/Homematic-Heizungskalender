// Heizkalender-Installer
// Copyright (C) 2026 Martin Richter (xMRi-Software) - heizkalender@m-ri.de
//
// Dieses Programm ist freie Software: Sie können es unter den Bedingungen
// der GNU General Public License, wie von der Free Software Foundation
// veröffentlicht, weitergeben und/oder modifizieren, entweder gemäß
// Version 3 der Lizenz oder (nach Ihrer Wahl) jeder späteren Version.
//
// Dieses Programm wird in der Hoffnung verteilt, dass es nützlich ist,
// jedoch OHNE JEDE GEWÄHRLEISTUNG; sogar ohne die implizite Gewährleistung
// der MARKTFÄHIGKEIT oder EIGNUNG FÜR EINEN BESTIMMTEN ZWECK.
// Weitere Details finden Sie in der GNU General Public License.
//
// Sie sollten eine Kopie der GNU General Public License zusammen mit
// diesem Programm erhalten haben. Falls nicht, siehe
// <https://www.gnu.org/licenses/>.
//
// SPDX-License-Identifier: GPL-3.0-or-later

#include <QImageIOPlugin>
#include <QIODevice>
#include <QImage>
#include <qt_windows.h>
#include <shlwapi.h>
#include <wincodec.h>
#include <wrl/client.h>

// Das schlanke statische Qt enthält PNG-Ressourcen für Mauszeiger, aber keinen PNG-Leser.
// Auch Qt selbst muss diese Bilder über QPixmap laden können, etwa an den Spaltengrenzen.
class WindowsPngReader final : public QImageIOHandler
{
public:
	// Die Signatur prüfen, ohne die Leseposition zu verändern.
	static bool isPng(QIODevice* input)
	{
		return input && input->peek(8) == QByteArrayLiteral("\x89PNG\r\n\x1a\n");
	}

	bool canRead() const override
	{
		return isPng(device());
	}

	// Das PNG im Speicher über die Windows Imaging Component mit Alphakanal dekodieren.
	bool read(QImage* image) override
	{
		using Microsoft::WRL::ComPtr;
		if (!canRead())
			return false;
		auto const data = device()->readAll();
		if (data.size() > UINT_MAX)
			return false;
		ComPtr<IStream> stream;
		stream.Attach(SHCreateMemStream(reinterpret_cast<BYTE const*>(data.constData()), UINT(data.size())));
		ComPtr<IWICBitmapDecoder> decoder;
		ComPtr<IWICBitmapFrameDecode> frame;
		ComPtr<IWICBitmapSource> source;
		UINT width = 0, height = 0;
		if (!stream || FAILED(CoCreateInstance(CLSID_WICPngDecoder, nullptr, CLSCTX_INPROC_SERVER,
											  IID_PPV_ARGS(&decoder))) ||
			FAILED(decoder->Initialize(stream.Get(), WICDecodeMetadataCacheOnDemand)) ||
			FAILED(decoder->GetFrame(0, &frame)) ||
			FAILED(frame->GetSize(&width, &height)) || !width || !height || width > UINT_MAX / 4 / height ||
			FAILED(WICConvertBitmapSource(GUID_WICPixelFormat32bppPBGRA, frame.Get(), &source)))
			return false;

		if (!allocateImage(QSize(int(width), int(height)), QImage::Format_ARGB32_Premultiplied, image))
			return false;
		return SUCCEEDED(source->CopyPixels(nullptr, UINT(image->bytesPerLine()), UINT(image->sizeInBytes()),
											image->bits()));
	}
};

// Den Leser nur in Builds ohne Qt-eigene PNG-Unterstützung statisch registrieren.
class WindowsPngPlugin final : public QImageIOPlugin
{
	Q_OBJECT
	Q_PLUGIN_METADATA(IID QImageIOHandlerFactoryInterface_iid FILE "WindowsPng.json")

public:
	Capabilities capabilities(QIODevice* device, QByteArray const& format) const override
	{
		if (format == "png" || (format.isEmpty() && WindowsPngReader::isPng(device)))
			return CanRead;
		return {};
	}

	QImageIOHandler* create(QIODevice* device, QByteArray const&) const override
	{
		auto* reader = new WindowsPngReader;
		reader->setDevice(device);
		reader->setFormat("png");
		return reader;
	}
};

Q_IMPORT_PLUGIN(WindowsPngPlugin)
#include "WindowsPng.moc"
