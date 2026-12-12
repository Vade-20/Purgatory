#include "SoulLedger.h"

#include "HAL/PlatformTime.h"
#include "Math/RandomStream.h"

// All text is plain ASCII: the engine's distance-field font has no curly quotes or dashes.

namespace
{
	FSoulRecord Soul(
		const TCHAR* Name, const TCHAR* Years, const TCHAR* Epithet, const TCHAR* Story,
		const TCHAR* Q1, const TCHAR* A1, const TCHAR* Q2, const TCHAR* A2,
		const TCHAR* HeavenEcho, const TCHAR* HellEcho,
		float Mercy, float Outcome, float Conscience, const FLinearColor& Tint)
	{
		FSoulRecord R;
		R.Name = Name;
		R.Years = Years;
		R.Epithet = Epithet;
		R.Story = Story;
		R.Inquiries.Add({ Q1, A1 });
		R.Inquiries.Add({ Q2, A2 });
		R.HeavenEcho = HeavenEcho;
		R.HellEcho = HellEcho;
		R.Mercy = Mercy;
		R.Outcome = Outcome;
		R.Conscience = Conscience;
		R.Tint = Tint;
		return R;
	}
}

TArray<FSoulRecord> SoulLedger::BuildSouls()
{
	TArray<FSoulRecord> Souls;

	Souls.Add(Soul(
		TEXT("ELENA MARSH"), TEXT("1979 - 2021"), TEXT("The Thief of Medicine"),
		TEXT("A single mother. When her son's insulin became unaffordable, she began stealing it from the pharmacy where she worked. She did it for six years. She was never caught, and she never stopped."),
		TEXT("Who paid the price?"),
		TEXT("Inspectors blamed a young clerk named Tomas for the missing stock. He was fired, and never worked in medicine again. Elena let it happen."),
		TEXT("Did she regret it?"),
		TEXT("Never. On her deathbed she said: \"I would rob every pharmacy on Earth for him.\" Her son is now a doctor who treats the uninsured for free."),
		TEXT("Elena weeps, and walks into the light whispering her son's name."),
		TEXT("Elena does not plead. \"Then I would do it again,\" she says, and descends."),
		1.0f, 0.5f, 1.0f, FLinearColor(0.55f, 0.75f, 1.0f)));

	Souls.Add(Soul(
		TEXT("CAPTAIN IDRIS VALEN"), TEXT("1950 - 1994"), TEXT("The Deserter"),
		TEXT("A soldier ordered to shell a village said to be hiding insurgents. He refused, and ordered his unit to stand down. He was court-martialled and imprisoned for disobeying a lawful order."),
		TEXT("Was the village innocent?"),
		TEXT("Mostly. Forty-one civilians lived there, eleven of them children. Three insurgents were hiding among them."),
		TEXT("What happened next?"),
		TEXT("Two days later, those same three insurgents ambushed a supply convoy. Eleven of his own soldiers died. Their families still curse his name."),
		TEXT("The captain salutes the empty air, for his eleven, and rises."),
		TEXT("\"I chose,\" he says quietly. \"I will carry it.\" He walks into the fire without looking back."),
		0.5f, -0.5f, 1.0f, FLinearColor(0.7f, 0.85f, 0.75f)));

	Souls.Add(Soul(
		TEXT("DR. MIRIAM OSEI"), TEXT("1958 - 2017"), TEXT("The Mercy Physician"),
		TEXT("Over twenty years, she quietly ended the lives of fourteen terminally ill patients who begged her to. Euthanasia was a crime where she practised. She was never charged."),
		TEXT("Did they all ask her?"),
		TEXT("Thirteen asked clearly, many times. The fourteenth could no longer speak. She decided based on his eyes, and on his pain."),
		TEXT("Did the families know?"),
		TEXT("Some later thanked her. One family believes their mother might have recovered. The doctors who reviewed the case disagree with each other."),
		TEXT("Miriam closes her eyes, as if listening for fourteen voices, and is gone into the light."),
		TEXT("\"Then let me ease the suffering down there,\" she says, and descends."),
		1.0f, 1.0f, 1.0f, FLinearColor(0.85f, 0.8f, 1.0f)));

	Souls.Add(Soul(
		TEXT("AUGUSTIN RELL"), TEXT("1931 - 2015"), TEXT("The Philanthropist"),
		TEXT("A chemical magnate whose factories poisoned three rivers. Thousands fell ill. In old age he gave forty billion dollars to fight malaria, saving an estimated two million lives."),
		TEXT("Why did he give?"),
		TEXT("His private diaries say: to be remembered as a good man. He calculated that charity was cheaper than cleaning the rivers."),
		TEXT("Were the rivers cleaned?"),
		TEXT("No. The towns downstream still have the highest cancer rates in the country. His name is carved over a hundred hospital doors."),
		TEXT("Augustin straightens his tie and strides toward the light, as though he had booked the room."),
		TEXT("\"Two million lives!\" he shouts as he falls. \"Does arithmetic mean nothing here?\""),
		1.0f, 1.0f, 0.0f, FLinearColor(1.0f, 0.85f, 0.55f)));

	Souls.Add(Soul(
		TEXT("DANNY KERR"), TEXT("1960 - 2023"), TEXT("The Reformed Killer"),
		TEXT("At nineteen, during a robbery, he shot and killed a shopkeeper. He served twenty-five years. After his release he founded a mentoring program that pulled over three thousand teenagers out of gangs."),
		TEXT("Did the family forgive?"),
		TEXT("The shopkeeper's widow never did. Her daughter did. She volunteered in Danny's program for ten years."),
		TEXT("Did he forgive himself?"),
		TEXT("No. He kept the shopkeeper's photograph on his desk every day for forty years."),
		TEXT("Danny looks back once, toward the world, then steps into the light."),
		TEXT("Danny nods, as if he always knew. \"That's fair,\" he says. \"That's fair.\""),
		1.0f, 0.5f, 0.0f, FLinearColor(0.6f, 0.9f, 0.95f)));

	Souls.Add(Soul(
		TEXT("SIMON ASHBY"), TEXT("1948 - 2020"), TEXT("The Bystander"),
		TEXT("He broke no laws. He paid his taxes and kept to himself. One winter evening he watched a man fall through the ice of a frozen pond, and walked on. He told no one."),
		TEXT("Why didn't he help?"),
		TEXT("He could not swim. He told himself someone else would call for help. No one did. The man was found in the spring."),
		TEXT("Anything else?"),
		TEXT("Nothing. Seventy-two quiet years. He neither helped nor harmed anyone else that anyone can find."),
		TEXT("Simon blinks, surprised, and shuffles toward the light, unsure he belongs there."),
		TEXT("\"But I never did anything,\" Simon whispers. The fire does not answer."),
		1.0f, 0.0f, -1.0f, FLinearColor(0.75f, 0.75f, 0.8f)));

	Souls.Add(Soul(
		TEXT("ROSA LINDQVIST"), TEXT("1972 - 2010"), TEXT("The Switch Operator"),
		TEXT("A railway controller saw a runaway freight train heading toward five track workers. She pulled the switch, diverting it onto a side track, where one man was eating his lunch. He died. The five lived."),
		TEXT("Who was the one?"),
		TEXT("Jonas, twenty-three, newly engaged. He had been told the side track was closed, and safe."),
		TEXT("What became of Rosa?"),
		TEXT("She was charged with manslaughter and acquitted. Two years later she took her own life."),
		TEXT("Rosa lifts her face to the light, and for the first time in years, she is not counting."),
		TEXT("Rosa only nods. \"I chose who died,\" she says. \"Someone has to answer for that.\""),
		0.5f, 1.0f, 0.0f, FLinearColor(0.95f, 0.7f, 0.75f)));

	Souls.Add(Soul(
		TEXT("PETER NOVAK"), TEXT("1939 - 2011"), TEXT("The Loving Liar"),
		TEXT("When their son died in a car crash, Peter's wife was in a hospice with weeks to live. He told her their son was working abroad, and for six weeks forged letters in the boy's voice. She died happy."),
		TEXT("Did she ever suspect?"),
		TEXT("On her last night she said: \"Tell him I know he is busy. Tell him I understand.\" Peter never learned whether she knew."),
		TEXT("Did the lie cost anything?"),
		TEXT("Peter skipped his own son's funeral to keep the secret. His daughter has not spoken to him since."),
		TEXT("Peter clutches a bundle of letters to his chest and walks, slowly, into the light."),
		TEXT("Peter lets the letters fall. They burn before they touch the ground."),
		1.0f, 1.0f, 0.5f, FLinearColor(0.8f, 0.7f, 1.0f)));

	Souls.Add(Soul(
		TEXT("NADIA FERRO"), TEXT("1975 - 2020"), TEXT("The Whistleblower"),
		TEXT("A nurse who discovered that infant deaths on her ward were being covered up. Reporting it went nowhere, so she leaked thousands of private patient files to the press. The scandal closed the ward."),
		TEXT("Whose files were they?"),
		TEXT("Two hundred families. Their children's diagnoses became public. One mother, whose illness was exposed in the papers, took her own life."),
		TEXT("Did it save anyone?"),
		TEXT("The inquiry found a surgeon whose errors had killed nine babies. He never operated again. Infant deaths in the region fell by half."),
		TEXT("Nadia lowers her eyes and walks into the light, carrying two hundred names."),
		TEXT("\"I would leak them again,\" Nadia says. \"Every one.\" She descends."),
		0.5f, 1.0f, 1.0f, FLinearColor(0.6f, 0.9f, 0.85f)));

	Souls.Add(Soul(
		TEXT("JUDGE HARLAN MOORE"), TEXT("1930 - 2008"), TEXT("The Law-Abiding Judge"),
		TEXT("He gave a nineteen-year-old fifteen years for a first, non-violent drug offence. He believed the law was cruel. He applied it anyway: \"If judges choose which laws to obey, there is no law at all.\""),
		TEXT("What became of the boy?"),
		TEXT("He was killed in a prison riot in his sixth year. His mother sat at the back of the judge's courtroom every Monday for a decade."),
		TEXT("Did he fight the law?"),
		TEXT("For thirty years he wrote to lawmakers, begging them to repeal it. They did, two years after his death."),
		TEXT("The judge bows his head, as if hearing a verdict he long expected, and rises."),
		TEXT("\"The law is the law,\" he says, and steps into the fire without protest."),
		0.5f, -1.0f, -1.0f, FLinearColor(0.75f, 0.78f, 0.9f)));

	Souls.Add(Soul(
		TEXT("ISAAC BRENNER"), TEXT("1944 - 2016"), TEXT("The Promise Keeper"),
		TEXT("He swore to his dying father he would never sell the family farm. Years later a developer offered a fortune for it, enough to pay for his daughter's spinal surgery abroad. He kept his word."),
		TEXT("What became of her?"),
		TEXT("She never walked again. She is a teacher now, and says she has made her peace. She has not spoken to her father in twenty years."),
		TEXT("And the farm?"),
		TEXT("It stands today exactly as his father left it. Isaac worked it alone until the day he died."),
		TEXT("Isaac nods once, like a man settling a debt, and walks toward the light."),
		TEXT("\"A promise is a promise,\" Isaac mutters, and goes down without looking back."),
		0.5f, -1.0f, 0.0f, FLinearColor(0.8f, 0.85f, 0.65f)));

	Souls.Add(Soul(
		TEXT("LENA KOVAC"), TEXT("1921 - 1999"), TEXT("The Informer"),
		TEXT("Under a dictatorship, the secret police told her she could keep her children if she reported on her neighbours. For eight years, she did. Twelve people were arrested. Four never came home."),
		TEXT("Was she truly at risk?"),
		TEXT("Yes. Another woman on her street refused. Her children were sent to state homes, and she never found them again."),
		TEXT("Did she ever atone?"),
		TEXT("When the regime fell, she testified against the police chief. She was the only witness from her street who dared."),
		TEXT("Lena reaches for two small hands that are not there, and walks into the light."),
		TEXT("\"I would choose them again,\" Lena whispers of her children, and falls."),
		1.0f, 0.5f, -0.5f, FLinearColor(0.7f, 0.75f, 0.95f)));

	Souls.Add(Soul(
		TEXT("MARCUS DELL"), TEXT("1966 - 2014"), TEXT("The Avenger"),
		TEXT("A drunk driver killed his nine-year-old daughter and walked free on a technicality. A year later, Marcus ran the man's car off a mountain road. He confessed at once, and died in prison."),
		TEXT("Who was the driver?"),
		TEXT("A man with three earlier convictions for drunk driving. He also had a wife and two young sons, asleep at home that night."),
		TEXT("Did Marcus regret it?"),
		TEXT("He said he regretted one thing only: that the man's sons now knew what it was like to lose someone."),
		TEXT("Marcus searches the light for a small figure, and runs toward it."),
		TEXT("\"Then he and I will meet again down there,\" Marcus says, and descends."),
		1.0f, 0.5f, 1.0f, FLinearColor(0.85f, 0.65f, 0.6f)));

	Souls.Add(Soul(
		TEXT("VIKTOR SALE"), TEXT("1902 - 1971"), TEXT("The Composer"),
		TEXT("His requiem has comforted millions of grieving people for a century. To write it, he abandoned his wife and three children to poverty, and never sent a single coin home."),
		TEXT("What of the children?"),
		TEXT("The eldest, twelve, left school for a mill to feed the others. The youngest died of a fever they could not afford to treat."),
		TEXT("Did he know the cost?"),
		TEXT("He wrote in a letter: \"They were the price of the music. One day the world will agree it was worth paying.\""),
		TEXT("Somewhere, faintly, his requiem begins to play as Viktor climbs."),
		TEXT("Viktor descends in silence. For once, there is no music."),
		1.0f, 1.0f, 0.0f, FLinearColor(0.9f, 0.8f, 0.95f)));

	Souls.Add(Soul(
		TEXT("DR. HANNAH LIU"), TEXT("1969 - 2024"), TEXT("The Vaccine Maker"),
		TEXT("During a deadly epidemic, she skipped the final safety trial and released her vaccine months early, against regulations. It is credited with saving four hundred thousand lives."),
		TEXT("Was anyone harmed?"),
		TEXT("Thirty-one people died of a rare reaction. The skipped trial would almost certainly have caught it."),
		TEXT("Why not wait?"),
		TEXT("Six thousand people were dying every day. She calculated that waiting would cost more lives than it saved. By her numbers, she was right."),
		TEXT("Hannah exhales, as if setting down a long calculation, and enters the light."),
		TEXT("\"Thirty-one,\" Hannah whispers. \"I knew their names.\" She descends."),
		0.5f, 1.0f, 1.0f, FLinearColor(0.65f, 0.95f, 0.8f)));

	Souls.Add(Soul(
		TEXT("ELI WARD"), TEXT("1951 - 2010"), TEXT("The Obedient Soldier"),
		TEXT("At nineteen, ordered to fire on a crowd of protesters, he obeyed. A man named Joseph Amari died from his bullet. Eli had been told the crowd was armed. It was not."),
		TEXT("What did he do after?"),
		TEXT("He testified against his commanding officers, which cost him every friend he had. He spent forty years campaigning against conscription."),
		TEXT("Did he meet the family?"),
		TEXT("Once. Joseph's widow shook his hand and said nothing. He called it the worst and best moment of his life."),
		TEXT("Eli lays down a rifle only he can see, and walks into the light."),
		TEXT("\"I was following orders,\" Eli begins. Then he stops, and descends."),
		1.0f, 0.0f, -1.0f, FLinearColor(0.7f, 0.8f, 0.7f)));

	Souls.Add(Soul(
		TEXT("SISTER AGNES"), TEXT("1890 - 1961"), TEXT("The Matron"),
		TEXT("In wartime she ran an orphanage and evacuated hundreds of children from a city under bombardment. In secret, rich families paid her to move their children to the front of the line."),
		TEXT("Where did the money go?"),
		TEXT("Every coin bought food and medicine for the orphans. Without it, the evacuation trains could not have run at all."),
		TEXT("Who was left behind?"),
		TEXT("Forty children were still waiting when the bombs fell on the station. Twelve of them died."),
		TEXT("Sister Agnes crosses herself and climbs, counting softly under her breath."),
		TEXT("\"Twelve,\" Agnes says. \"I have prayed for them every day.\" She descends."),
		0.5f, 1.0f, 0.5f, FLinearColor(0.95f, 0.9f, 0.8f)));

	Souls.Add(Soul(
		TEXT("JAMES PORTER"), TEXT("1958 - 2022"), TEXT("The Ordinary Man"),
		TEXT("Nothing remarkable. He lied when it was easy, cheated on his wife once, and took small things from work. He also visited his mother every Sunday and volunteered at a shelter every Christmas."),
		TEXT("Was he sorry?"),
		TEXT("For some things. Not for others. He never told his wife about the affair. She found out at his funeral."),
		TEXT("Who mourned him?"),
		TEXT("His mother, his ex-wife, a few old friends, and the shelter volunteers, who named a cot after him."),
		TEXT("James looks around, surprised to be chosen, and shuffles toward the light."),
		TEXT("\"Fair enough,\" James shrugs, though his hands are shaking. He descends."),
		1.0f, 0.0f, 0.0f, FLinearColor(0.75f, 0.8f, 0.85f)));

	return Souls;
}

TArray<FSoulRecord> SoulLedger::DrawRound(int32 Count)
{
	TArray<FSoulRecord> Pool = BuildSouls();
	FRandomStream Rng(static_cast<int32>(FPlatformTime::Cycles()));
	// Fisher-Yates shuffle, then take the first Count.
	for (int32 i = Pool.Num() - 1; i > 0; --i)
	{
		Pool.Swap(i, Rng.RandRange(0, i));
	}
	if (Pool.Num() > Count)
	{
		Pool.SetNum(Count);
	}
	return Pool;
}
