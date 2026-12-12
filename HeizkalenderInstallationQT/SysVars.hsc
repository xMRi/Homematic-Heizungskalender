
!// Ausgabe alle Systemvariablen: Name, Inhalt, Beschreibung, Type, SubType, Protokolliert, Sichtbar
string vrp="";
string vid;
foreach(vid, dom.GetObject(ID_SYSTEM_VARIABLES).EnumIDs()){
  object sysVar = dom.GetObject(vid);
  if (!sysVar.Name().StartsWith(vrp # "HK")) { continue; }
  string sValue = sysVar.Value().ToString();
  sValue = sValue.Replace("%","%25").Replace("\r","%0D").Replace("\n","%0A").Replace("\t","%09");
  string sInfo = sysVar.DPInfo();
  sInfo = sInfo.Replace("%","%25").Replace("\r","%0D").Replace("\n","%0A").Replace("\t","%09");
  WriteLine(vid # "\t" # 
			sysVar.Name() # "\t" # 
            sValue # "\t" # 
            sInfo # "\t" # 
            sysVar.ValueType() # "\t" #  
            sysVar.ValueSubType() # "\t" #  
            sysVar.DPArchive() # "\t" # 
            sysVar.Visible());
}
