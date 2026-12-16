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

#include "Data.h"
#include <type_traits>
#include <cmath>
#ifdef Q_OS_WIN
#include <qt_windows.h>
#include <shlwapi.h>

// Die natürliche Sortierung des Windows-Propertysheets beibehalten.
int CompareLogicalWindows(QString const& left, QString const& right)
{
	return StrCmpLogicalW(reinterpret_cast<LPCWSTR>(left.utf16()), reinterpret_cast<LPCWSTR>(right.utf16()));
}
#endif

// Die CCU verwendet sechs Nachkommastellen, im Raumwert entfallen nachgestellte Nullen.
static QString RoomNumber(double value)
{
	auto text = QString::number(value, 'f', 6);
	while (text.endsWith('0'))
		text.chop(1);
	if (text.endsWith('.'))
		text.chop(1);
	return text;
}

// Bei fehlender Vorgabe gilt die Grundtemperatur des ursprünglichen Installers.
double GetGrundTemperatur(CListSystemVariables const& vars, QString const& prefix)
{
	auto const* variable = vars.Find(prefix + "HK2-Grundtemperatur");
	return variable ? variable->m_strContent.toDouble() : 16.0;
}

// ReGa liefert Nummern, die Datei SYSVARS-InitValues.txt verwendet die symbolischen Namen.
DataType StringToDataType(QString const& str)
{
	static QMap<QString, DataType> const types{
		{"ivtstring", DataType::ivtString}, {"ivtbinary", DataType::ivtBinary}, {"ivtfloat", DataType::ivtFloat}};
	return types.value(str.toLower(), static_cast<DataType>(str.toInt()));
}

DataSubType StringToDataSubType(QString const& str)
{
	static QMap<QString, DataSubType> const types{{"istgeneric", DataSubType::istGeneric},
												  {"istbool", DataSubType::istBool},
												  {"istinteger", DataSubType::istInteger},
												  {"istalarm", DataSubType::istAlarm},
												  {"istchar8859", DataSubType::istChar8859}};
	bool ok;
	int const n = str.toInt(&ok);
	return ok ? static_cast<DataSubType>(n) : types.value(str.toLower(), DataSubType::istUnknown);
}

static bool StringToBool(QString const& str)
{
	return str.compare("true", Qt::CaseInsensitive) == 0 || str.toInt() != 0;
}

QString BoolToString(bool value)
{
	return value ? "true" : "false";
}

// Die Spaltenfolge entspricht SysVars.hsc und der Vorgabedatei.
CDataSystemVariable::CDataSystemVariable(QStringList const& fields)
	: m_id(fields.value(0).toInt()), m_strName(fields.value(1)), m_strContent(fields.value(2)),
	  m_strContentOld(m_strContent), m_strDescription(fields.value(3)), m_dataType(StringToDataType(fields.value(4))),
	  m_dataSubType(StringToDataSubType(fields.value(5))), m_bProtocoll(StringToBool(fields.value(6))),
	  m_bVisible(StringToBool(fields.value(7))), m_strAttributes(fields.value(8))
{
}

// Ungültige Eingaben bleiben bis zur Prüfung vor dem Speichern sichtbar.
void CDataSystemVariable::SetContent(QString const& str)
{
	m_strContent = str;
	if (m_dataType == DataType::ivtBinary)
	{
		auto const value = str.toLower();
		if (value == "true" || value == "false" || value == "0" || value == "1")
			m_strContent = BoolToString(StringToBool(value));
	}
	if (m_dataType == DataType::ivtFloat)
	{
		bool ok, oldOk;
		double const value = QString(str).replace(',', '.').toDouble(&ok);
		double const old = m_strContentOld.toDouble(&oldOk);
		if (ok && std::isfinite(value))
		{
			m_strContent = QString::number(value, 'f', 6);
			if (oldOk && QString::number(old, 'f', 6) == m_strContent)
				m_strContent = m_strContentOld;
		}
	}
	m_bModified = m_strContent != m_strContentOld;
}

void CDataSystemVariable::InitNeuerRaum(QString const& strName, QString const& roomPrefix)
{
	*this = CDataSystemVariable{};
	m_strName = strName;
	m_strContent = "0;H;IP;20;0;30;Heizgruppe: " + strName.mid(roomPrefix.size());
	m_strDescription = "Raumbeschreibung für alle HK-Skripte";
	m_dataType = DataType::ivtString;
	m_dataSubType = DataSubType::istChar8859;
	m_bNew = m_bProtocoll = m_bVisible = true;
}

// Zusatzangaben wie Einheit und Grenzwerte werden beim Anlegen benötigt.
QMap<QString, QString> CDataSystemVariable::GetAttributesAsMap() const
{
	QMap<QString, QString> result;
	for (auto const& attr : m_strAttributes.split(';', Qt::SkipEmptyParts))
		result.insert(attr.section('=', 0, 0), attr.section('=', 1));
	return result;
}

QStringList CDataSystemVariable::GetFields() const
{
	QStringList row{QString::number(m_id),
					m_strName,
					m_strContent,
					m_strDescription,
					QString::number(int(m_dataType)),
					QString::number(int(m_dataSubType)),
					BoolToString(m_bProtocoll),
					BoolToString(m_bVisible)};
	if (!m_strAttributes.isEmpty())
		row.append(m_strAttributes);
	return row;
}

bool CDataSystemVariable::SameType(CDataSystemVariable const& other) const
{
	return m_dataType == other.m_dataType && m_dataSubType == other.m_dataSubType;
}

// Der Vergleich berücksichtigt den CCU-Inhalt, nicht die internen Änderungsmerker.
bool CDataSystemVariable::operator==(CDataSystemVariable const& other) const
{
	return SameType(other) && m_id == other.m_id && m_strName == other.m_strName &&
		   m_strContent == other.m_strContent && m_strDescription == other.m_strDescription &&
		   m_bProtocoll == other.m_bProtocoll && m_bVisible == other.m_bVisible &&
		   m_strAttributes == other.m_strAttributes;
}

// Das Datum hinter „Stand“ lesen. Ohne gültiges Datum ist kein Versionsvergleich möglich.
QDate ParseDate(QString const& script)
{
	static QRegularExpression const date(R"(Stand:\s*(\d{1,2})\.(\d{1,2})\.(\d{4}))",
										 QRegularExpression::CaseInsensitiveOption);
	auto const m = date.match(script);
	return QDate(m.captured(3).toInt(), m.captured(2).toInt(), m.captured(1).toInt());
}

CDataProgram::CDataProgram(QStringList const& fields)
	: m_id(fields.value(0).toInt()), m_strName(fields.value(1)), m_strProgBeschreibung(fields.value(2)),
	  m_bActive(StringToBool(fields.value(3))), m_strSkriptAlt(fields.value(4))
{
	SetScript(m_strSkriptAlt);
}

// Beim Aktualisieren bleiben der gelesene Skripttext und die Objekt-ID erhalten.
void CDataProgram::SetScript(QString const& script)
{
	m_strSkript = script;
	m_strSkriptBeschreibung = script.section('\n', 0, 0);
	m_date = ParseDate(script);
	m_bModified = m_strSkript != m_strSkriptAlt;
}

QStringList CDataProgram::GetFields() const
{
	return {QString::number(m_id), m_strName, m_strProgBeschreibung, BoolToString(m_bActive), m_strSkript};
}

// Erst Zeilen und Spalten trennen, dann maskierte Zeichen genau einmal zurückwandeln.
// Bei fehlerhaften Daten wird die gesamte Antwort verworfen.
template <class TData> bool TDataList<TData>::LoadFromString(QByteArray const& data)
{
	TDataList result;
	for (auto line : data.split('\n'))
	{
		if (line.endsWith('\r'))
			line.chop(1);
		if (line.isEmpty())
			continue;
		auto fields = QString::fromLatin1(line).split('\t');
		if (fields.size() < TData::FieldCount || fields[0].toInt() <= 0 || fields[1].isEmpty() || result.contains(fields[1]))
			return false;
		for (int index : {2, std::is_same_v<TData, CDataProgram> ? 4 : 3})
			fields[index].replace("%0D", "\r").replace("%0A", "\n").replace("%09", "\t").replace("%25", "%");
		result.insert(fields[1], TData(fields));
	}
	this->swap(result);
	return true;
}

template class TDataList<CDataSystemVariable>;
template class TDataList<CDataProgram>;

// Erst über den gemeinsamen Index verknüpfen, dann nach Ressourcen-ID sortieren.
CMapRaumListe LoadRoomMapFromSysVars(CListSystemVariables const& vars, QString const& prefix)
{
	CMapRaumListe result;
	auto const ids = vars.value(prefix + "HK1-R-Liste").m_strContent.split(';');
	auto const groups = vars.value(prefix + "HK2-HKG-Liste").m_strContent.split(';');
	for (int i = 0; i < ids.size(); ++i)
	{
		// Die Position in HK1-R-Liste verbindet die Ressource mit ihrer Raumgruppe
		// in HK2-HKG-Liste. Erst nach dem Zuordnen darf die Anzeige umsortiert werden.
		auto const id = ids[i].section('=', 0, 0);
		if (id.isEmpty())
			continue;
		auto& entry = result[id];
		entry.m_strResourceName = ids[i].section('=', 1);
		entry.m_lstRaeume.append(groups.value(i).split('+', Qt::SkipEmptyParts));
	}
	return result;
}

// Leere Gruppen in der Mitte müssen erhalten bleiben, sonst verschieben sich die Zuordnungen.
void SaveRoomMapToSysVars(CMapRaumListe const& rooms, CListSystemVariables& vars, QString const& prefix)
{
	// Reines Umsortieren darf keine Änderung erzeugen. ID und Zuordnung stets gemeinsam vergleichen.
	auto const previous = LoadRoomMapFromSysVars(vars, prefix);
	if (previous.size() == rooms.size() && std::equal(previous.begin(), previous.end(), rooms.begin(),
		[](auto const& a, auto const& b)
		{
			return a.first == b.first && a.second.m_strResourceName == b.second.m_strResourceName &&
				   a.second.m_lstRaeume == b.second.m_lstRaeume;
		}))
		return;
	QStringList ids, groups;
	for (auto const& [id, entry] : rooms)
	{
		ids << (entry.m_strResourceName.isEmpty() ? id : id + "=" + entry.m_strResourceName);
		groups << entry.m_lstRaeume.join('+');
	}
	while (!groups.isEmpty() && groups.last().isEmpty())
		groups.removeLast();
	vars[prefix + "HK1-R-Liste"].SetContent(ids.join(';'));
	vars[prefix + "HK2-HKG-Liste"].SetContent(groups.join(';'));
}

QString CleanupNameForRoom(QString name)
{
	for (auto const c : QString(" ;+='\"#.:"))
		name.remove(c);
	return name;
}

CDataDevice::CDataDevice(QStringList const& fields)
	: m_strName(fields.value(2)), m_strDevName(fields.value(0)), m_strDevType(fields.value(1)),
	  m_strDataPoint(fields.value(4)), m_channelType(static_cast<ChannelType>(fields.value(3).toInt())),
	  m_operations(fields.value(5).toInt())
{
}

// Gerätezeile wie im MFC-Datenmodell ohne Operationsmaske ausgeben.
QString CDataDevice::GetDataAsLine() const
{
	return QStringList{m_strDevName, m_strDevType, m_strName, QString::number(int(m_channelType)),
					   m_strDataPoint}.join('\t');
}

bool CDataDevice::IsActualTemperature() const
{
	auto const dp = GetDataPointName();
	return dp == "ACTUAL_TEMPERATURE" || dp == "TEMPERATURE";
}

bool CDataDevice::IsSetPointTemperature() const
{
	auto const dp = GetDataPointName();
	return dp == "SET_POINT_TEMPERATURE" || dp == "SET_TEMPERATURE" || dp == "SETPOINT";
}

// Ein Kanal kann mehrere Datenpunkte liefern. Die Liste muss alle behalten.
bool CListDevices::LoadFromString(QByteArray const& data)
{
	CListDevices result;
	for (auto line : data.split('\n'))
	{
		if (line.endsWith('\r'))
			line.chop(1);
		if (line.isEmpty())
			continue;
		auto const fields = QString::fromLatin1(line).split('\t');
		if (fields.size() == 2 && fields[0] == "TEMPVAR")
			result.temperatureVariables.append(fields[1]);
		else if (fields.size() == 2 && fields[0] == "SWITCHVAR")
			result.switchVariables.append(fields[1]);
		else if (fields.size() >= 6)
			result.append(CDataDevice(fields));
		else
			return false;
	}
	*this = std::move(result);
	return true;
}

// Ältere Räume können den Modus V enthalten. Fehlende Zusatzwerte durch die üblichen Vorgaben ergänzen.
void SRaumDaten::LoadFromString(QString const& strName, QString const& value, double defaultBase)
{
	m_strName = strName;
	auto const parts = value.split(';');
	m_strStatus = parts.value(0);
	m_strMode = parts.value(1);
	if (m_strMode == "V")
		m_strMode = "S";
	m_strDevTyp = parts.value(2);
	// Ab dem siebten Feld gehört der gesamte Rest zum Aktor, auch bei mehreren Kanälen.
	m_strAktor = value.section(';', 6);
	auto const temperatures = parts.value(3).split('/');
	auto const times = parts.value(4).split('*');
	m_dblTemp = temperatures.value(0).toDouble();
	m_dblTempG = temperatures.value(1).isEmpty() ? defaultBase : temperatures[1].toDouble();
	m_iVBegin = times.value(0).toInt();
	m_dblFaktor = times.value(1).isEmpty() ? 1.0 : times[1].toDouble();
	m_iVMininum = times.value(2).isEmpty() ? 15 : times[2].toInt();
	m_iVEnde = parts.value(5).toInt();
}

// Den Raumwert für die Heizkalender-Skripte zusammensetzen. Standardwerte dürfen entfallen.
QString SRaumDaten::GetAsString(double defaultBase) const
{
	QString temperatures = RoomNumber(m_dblTemp);
	if (m_dblTempG != defaultBase)
		temperatures += "/" + RoomNumber(m_dblTempG);
	QString times = QString::number(m_iVBegin);
	// Bei abweichender Mindestzeit den Platz für den Faktor auch dann freihalten, wenn er 1 ist.
	if (m_dblFaktor != 1 || m_iVMininum != 15)
		times += "*";
	if (m_dblFaktor != 1)
		times += RoomNumber(m_dblFaktor);
	if (m_iVMininum != 15)
		times += "*" + QString::number(m_iVMininum);
	return QStringList{m_strStatus, m_strMode, m_strDevTyp, temperatures, times, QString::number(m_iVEnde), m_strAktor}
		.join(';');
}
