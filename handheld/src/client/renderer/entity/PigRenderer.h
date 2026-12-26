#ifndef NET_MINECRAFT_CLIENT_RENDERER_ENTITY__PigRenderer_H__
#define NET_MINECRAFT_CLIENT_RENDERER_ENTITY__PigRenderer_H__

//package net.minecraft.client.renderer.entity;

#include "../../model/Model.h"
#include "../../../world/entity/animal/Pig.h"

class PigRenderer: public MobRenderer
{
	typedef MobRenderer super;
public:
    PigRenderer(Model* model, Model* armor, float shadow)
	:	super(model, shadow)
	{
		setArmor(model); // the saddle is a second skin
    }

    //void render(Entity* mob, float x, float y, float z, float rot, float a) {
    //    super::render(mob, x, y, z, rot, a);
    //}    
protected:
	int prepareArmor(Mob* pig, int layer, float a) {
		if (layer || !((Pig*)pig)->hasSaddle()) return -1;
		bindTexture("mob/java/pig_saddle.png");
		return 1;
	}
};

#endif /*NET_MINECRAFT_CLIENT_RENDERER_ENTITY__PigRenderer_H__*/
