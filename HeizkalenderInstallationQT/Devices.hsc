
!//  ChannelType ictHSS 17, ictHSSBinaryActuator 3, ictBinaryActuator 26
!// Ausgabe: DevName, Gerätetyp, Channelname, ChannelType, DataPoint, Operation
string datapoint;
foreach (datapoint, dom.GetObject(ID_DATAPOINTS).EnumUsedNames())
{
  !// Wir suchen nur die Schlüsselworte SET_POINT_TEMPERATURE, SET_TEMPERATURE, SETPOINT, STATE, TEMPERATURE
  if (datapoint.EndsWith(".SET_POINT_TEMPERATURE") ||
      datapoint.EndsWith(".SET_TEMPERATURE") ||
      datapoint.EndsWith(".SETPOINT") ||
	  datapoint.EndsWith(".ACTUAL_TEMPERATURE") ||
      datapoint.EndsWith(".TEMPERATURE") ||
      datapoint.EndsWith(".STATE")) {
    ! WriteLine(datapoint);
    var dp = dom.GetObject(datapoint);
    var ch = dom.GetObject(dp.Channel());
    var dv = dom.GetObject(ch.Device());
    if ((ch.ChannelType()==ictHSS) || (ch.ChannelType()==ictHSSBinaryActuator) || (ch.ChannelType()==ictBinaryActuator) || (ch.ChannelType()==ictWeatherStation))
    {
      WriteLine(dv.Name() # "\t" # dv.Label() # "\t" # ch.Name() # "\t" # ch.ChannelType() # "\t" # datapoint # "\t" # dp.Operations());
    }
  }
}
!// Nur die Namen der für Raumzuordnungen nutzbaren Systemvariablen lesen.
string varId;
foreach(varId, dom.GetObject(ID_SYSTEM_VARIABLES).EnumIDs()) {
  object sv = dom.GetObject(varId);
  if ((sv.ValueType()==ivtFloat) && (sv.ValueSubType()==istGeneric)) {
    WriteLine("TEMPVAR\t" # sv.Name());
  } elseif ((sv.ValueType()==ivtBinary) && (sv.ValueSubType()==istBool)) {
    WriteLine("SWITCHVAR\t" # sv.Name());
  }
}
