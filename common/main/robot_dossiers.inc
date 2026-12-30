// First Strike IDs. Notes paraphrase the PTMC briefings and describe tactics.
// Additional roster reference: https://www.budwin.net/insectoid/dos/descent/d1robots.html
struct robot_dossier {
    const char *name,*role,*weapon,*line1,*line2,*line3,*advice;
};
static constexpr robot_dossier dossiers[]={
    {"Medium Hulk","Demolition","Concussion missiles","PTMC sent these armored machines","deep underground to set charges.","Its armor can take a heavy blast.","Sidestep both shots before closing."},
    {"Medium Lifter","Maintenance","Diamond swingarms","The arms that once cut through","porous rock can tear into a ship.","A lifter needs no ammunition.","Back away as it starts its charge."},
    {"Spider","Ore processing","Mass drivers","Rubble once went into the cavity","under this machine for sorting.","Watch what comes out of it now.","Check the wreck for Baby Spiders."},
    {"Class 1 Drone","Survey","Pulse cutters","A common sight on PTMC survey","runs. The scout carries two rock","cutters on its small frame.","Break up groups at the doorway."},
    {"Class 2 Drone","Survey","Argon lasers","This larger scout carries a pair","of welding lasers. Corner one and","it fires in quick succession.","Slide across its line of fire."},
    {"Cloaked Driller","Stealth tunneling","Mass driver","A drill rig under a cloak is easy","to miss in a dark shaft. Its first","burst can give away its position.","Use the radar to find its bearing."},
    {"Cloaked Hulk","Stealth demolition","Concussion missiles","The telltale bulk of a missile","carrier disappears under a cloak.","Its rockets still leave a trail.","Trace the exhaust back to its source."},
    {"Class 2 Supervisor","Coordination","Unarmed","PTMC used this mobile control","unit to coordinate work crews.","It can open doors in the mine.","Watch for other robots coming through."},
    {"Secondary Lifter","Utility","Heavy laser","PTMC deployed these machines in","small crews. A single lifter can","keep up a rapid burst of fire.","Look for a second unit on the flank."},
    {"Class 1 Heavy Driller","Military prototype","Plasma cannons","A military contract produced this","heavy drilling rig. Twin plasma","cannons protect its armored hull.","Keep moving across the plasma stream."},
    {"Class 3 Gopher","Courier","Proximity bombs","Once trusted with messages and","valuable ore, this courier leaves","mines in the path of pursuers.","Shoot the bombs from a distance."},
    {"Laser Platform","Analysis","Rapid laser","This Class 2 analysis platform","trades mobility for a firing lane.","A single mount covers a corridor.","Attack from above or below."},
    {"Missile Platform","Analysis","Concussion missiles","The missile variant carries much","more armor than the laser model.","The same low profile hides it.","Leave room to dodge its salvo."},
    {"Red Triangle","Reserve chassis","Unarmed","This unusual frame is in the PTMC","catalog but never appears in the","original First Strike campaign.","Custom mines may use it as a bomber."},
    {"Baby Spider","Ore processing","Light laser","The smallest spider fits inside","a full-size processing unit. One","wreck can release several of them.","Leave space around a fallen Spider."},
    {"Fusion Hulk","Heavy assault","Fusion cannons","Nicknamed the Mini Boss, this","massive hulk carries a pair of","fusion cannons into the mine.","Fire from cover between volleys."},
    {"Super Hulk","Heavy assault","Homing missiles","The red hull identifies a missile","carrier whose rounds can follow","a turning target around a bend.","Break pursuit with a tight corner."},
    {"Level 7 Boss","Command unit","Smart missiles","This machine guards the core of","Mercury. It can vanish and move","to a new firing position.","Keep moving after a missile bursts."},
    {"Cloaked Lifter","Stealth maintenance","Swingarms","The cloak hides the approach of","a close range attacker. By the","first impact it is beside you.","Check the rear camera while retreating."},
    {"Class 1 Driller","Tunneling prototype","Mass driver","PTMC tested this fast drill in","partly molten rock. Its uranium","rounds cross a room in an instant.","Break its sightline immediately."},
    {"Small Hulk","Mining","Heavy argon lasers","This compact borer carries heavy","cutting gear but can still turn","quickly in a narrow tunnel.","Keep it out of the side passages."},
    {"Advanced Lifter","Utility","Tungsten swingarms","Four tungsten arms give this","quiet model a wide reach. Crews","can approach from several sides.","Watch the rear as you engage."},
    {"Defense Prototype","Sentry","Quad argon cannons","Built for guard duty, this unit","can sustain four streams of fire","without overheating its cutters.","Do not wait for a cooling break."},
    {"Level 27 Boss","Final command unit","Mega missiles","Deep in Charon mine a second","command machine can teleport and","bring in more robots to fight.","Avoid walls when a Mega is inbound."},
};
