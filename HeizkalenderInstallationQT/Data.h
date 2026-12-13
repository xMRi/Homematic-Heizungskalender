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

#pragma once
#include <QtCore>
#include <map>

// Gemeinsame Merkmale wie in Data.h des MFC-Installers.
struct CDataEntry
{
	bool m_bNew{}, m_bModified{}, m_bDeleted{};
};

// Die Nummern entsprechen ValueType und ValueSubType der CCU.
enum class DataType
{
	ivtUnknown = 0,
	ivtBinary = 2,
	ivtFloat = 4,
	ivtString = 20
};
enum class DataSubType
{
	istUnknown = -1,
	istGeneric = 0,
	istBool = 2,
	istInteger = 4,
	istAlarm = 6,
	istChar8859 = 11
};

DataType StringToDataType(QString const& str);
DataSubType StringToDataSubType(QString const& str);
QString BoolToString(bool value);
QDate ParseDate(QString const& script);

class CDataSystemVariable : public CDataEntry
{
public:
	static constexpr int FieldCount = 8;
	CDataSystemVariable() = default;
	explicit CDataSystemVariable(QStringList const& fields);
	int m_id{};
	QString m_strName, m_strContent, m_strContentOld, m_strDescription;
	DataType m_dataType{DataType::ivtUnknown};
	DataSubType m_dataSubType{DataSubType::istUnknown};
	bool m_bModifiedName{}, m_bProtocoll{}, m_bVisible{};
	QString m_strAttributes;

	void SetContent(QString const& str);

	void ClearContent()
	{
		SetContent({});
	}

	void InitNeuerRaum(QString const& strName, QString const& roomPrefix);
	QMap<QString, QString> GetAttributesAsMap() const;
	QStringList GetFields() const;
	bool SameType(CDataSystemVariable const& other) const;
	bool operator==(CDataSystemVariable const& other) const;

	bool operator!=(CDataSystemVariable const& other) const
	{
		return !(*this == other);
	}
};

class CDataProgram : public CDataEntry
{
public:
	static constexpr int FieldCount = 5;
	CDataProgram() = default;
	explicit CDataProgram(QStringList const& fields);
	int m_id{};
	QString m_strName, m_strProgBeschreibung;
	QDate m_date;
	bool m_bActive{};
	QString m_strSkriptBeschreibung, m_strSkript, m_strSkriptAlt;

	void SetScript(QString const& script);
	QStringList GetFields() const;
};

// Die Qt-Seiten greifen über den vollständigen Namen einschließlich Präfix zu.
// Ausschließlich die Simulation speichert die ursprünglichen Spaltenlisten.
template <class TData> class TDataList : public QMap<QString, TData>
{
public:
	TData const* Find(QString const& name) const
	{
		auto const it = this->constFind(name);
		return it == this->cend() || it->m_bDeleted ? nullptr : &it.value();
	}

	bool LoadFromString(QByteArray const& data);

	friend QDataStream& operator<<(QDataStream& stream, TDataList const& list)
	{
		QMap<QString, QStringList> rows;
		for (auto const& entry : list)
			rows.insert(entry.m_strName, entry.GetFields());
		return stream << rows;
	}

	friend QDataStream& operator>>(QDataStream& stream, TDataList& list)
	{
		QMap<QString, QStringList> rows;
		stream >> rows;
		list.clear();
		for (auto it = rows.cbegin(); it != rows.cend(); ++it)
		{
			if (it.value().size() < TData::FieldCount || it.value().value(1) != it.key())
			{
				stream.setStatus(QDataStream::ReadCorruptData);
				break;
			}
			list.insert(it.key(), TData(it.value()));
		}
		return stream;
	}
};

using CListSystemVariables = TDataList<CDataSystemVariable>;
using CListPrograms = TDataList<CDataProgram>;

struct SRaumDesc
{
	QString m_strResourceName;
	QStringList m_lstRaeume;
};

// Wie im PropertySheet steht Ressource 2 vor Ressource 10.
#ifdef Q_OS_WIN
int CompareLogicalWindows(QString const& left, QString const& right);
#endif
struct COMPARE_LOGICAL
{
	QCollator collator{QLocale(QLocale::German)};

	COMPARE_LOGICAL()
	{
		collator.setNumericMode(true);
	}

	bool operator()(QString const& left, QString const& right) const
	{
		#ifdef Q_OS_WIN
		int const order = CompareLogicalWindows(left, right);
#else
		int const order = collator.compare(left, right);
#endif
		return order == 0 ? left < right : order < 0;
	}
};

using CMapRaumListe = std::map<QString, SRaumDesc, COMPARE_LOGICAL>;
CMapRaumListe LoadRoomMapFromSysVars(CListSystemVariables const& vars, QString const& prefix);
void SaveRoomMapToSysVars(CMapRaumListe const& rooms, CListSystemVariables& vars, QString const& prefix);
double GetGrundTemperatur(CListSystemVariables const& vars, QString const& prefix);
QString CleanupNameForRoom(QString name);

enum class ChannelType
{
	ictUnknown = 0,
	ictHSS = 17,
	ictWeatherStation = 22,
	ictHSSBinaryActuator = 3,
	ictBinaryActuator = 26
};
enum class Operation
{
	OPERATION_READ = 1,
	OPERATION_WRITE = 2,
	OPERATION_EVENT = 4
};

class CDataDevice : public CDataEntry
{
public:
	explicit CDataDevice(QStringList const& fields);
	QString m_strName, m_strDevName, m_strDevType, m_strDataPoint;
	ChannelType m_channelType{};
	int m_operations{};

	bool ChannelTypeWeatherStation() const
	{
		return m_channelType == ChannelType::ictWeatherStation;
	}

	bool ChannelTypeHeizung() const
	{
		return m_channelType == ChannelType::ictHSS || ChannelTypeWeatherStation();
	}

	bool ChannelTypeSchalten() const
	{
		return !ChannelTypeHeizung();
	}

	QString GetDataPointName() const
	{
		return m_strDataPoint.section('.', -1);
	}

	QString GetDataAsLine() const;
	bool IsActualTemperature() const;
	bool IsSetPointTemperature() const;

	bool IsState() const
	{
		return GetDataPointName() == "STATE";
	}

	bool CanWrite() const
	{
		return m_operations & static_cast<int>(Operation::OPERATION_WRITE);
	}

	bool CanRead() const
	{
		return m_operations & static_cast<int>(Operation::OPERATION_READ);
	}
};

class CListDevices : public QList<CDataDevice>
{
public:
	bool LoadFromString(QByteArray const& data);
	QStringList temperatureVariables, switchVariables;
};

// Die Grundtemperatur stammt aus den Einstellungen der jeweiligen Installation.
struct SRaumDaten
{
	QString m_strName, m_strMode, m_strDevTyp, m_strAktor, m_strStatus;
	double m_dblTemp{}, m_dblTempG{}, m_dblFaktor{};
	int m_iVBegin{}, m_iVEnde{}, m_iVMininum{};
	void LoadFromString(QString const& strName, QString const& str, double defaultBase);
	QString GetAsString(double defaultBase) const;
};
