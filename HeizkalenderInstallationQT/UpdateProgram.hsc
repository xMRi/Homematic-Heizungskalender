
object oProgram = dom.GetObject(%1%);
if (oProgram && oProgram.Type()==OT_PROGRAM) {
  string sName = oProgram.Name();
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
              oRuleSingleDestination.DestinationValue("%2%");
			  WriteLine("Update script for program " # %1% # " " # sName);
            }
          }
        }
      }
    }
  }
}

