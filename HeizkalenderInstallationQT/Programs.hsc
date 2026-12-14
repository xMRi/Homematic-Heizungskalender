
!// Programme des Präfixes und globale Tools
string vrp="";
string sProgramId;
foreach(sProgramId, dom.GetObject(ID_PROGRAMS).EnumUsedIDs()) {
  object oProgram = dom.GetObject(sProgramId);
  if (oProgram) {
    string sName = oProgram.Name();
    if ((vrp!="") && (!sName.StartsWith(vrp)) && (!sName.StartsWith("Tool-"))){
      continue;
    }
    string sDesc = oProgram.PrgInfo().Trim();
    sDesc = sDesc.Replace("%","%25").Replace("\r","%0D").Replace("\n","%0A").Replace("\t","%09");
    boolean bActive = oProgram.Active();
    string sScript="";
    object oRule = oProgram.Rule();
    if(oRule)
    {
      object oRuleDestination = oRule.RuleDestination();
      if(oRuleDestination)
      {
        integer iDestinationSingleCount = oRuleDestination.DestSingleCount();
        if(iDestinationSingleCount > 0)
        {
          string strEnum;
          foreach(strEnum, system.GenerateEnum(0,(iDestinationSingleCount - 1)))
          {
            object oRuleSingleDestination = oRuleDestination.DestSingleDestination(strEnum);
            if(oRuleSingleDestination)
            {
              integer iDestinationValueType = oRuleSingleDestination.DestinationValueType();
              if(iDestinationValueType == ivtString)
              {
                sScript = oRuleSingleDestination.DestinationValue();
				sScript = sScript.Replace("\r\n", "\n")
								 .Replace("%", "%25")
								 .Replace("\n", "%0A")
								 .Replace("\t", "%09");									 	
              }
            }
          }
        }
      }
    }
    WriteLine(sProgramId # "\t" # sName # "\t" # sDesc # "\t" # bActive # "\t" # sScript );
  }
}
