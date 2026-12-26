#ifndef ENCHANT_TABLE_ENTITY_H__
#define ENCHANT_TABLE_ENTITY_H__
#include "TileEntity.h"

/** Only there for the book that floats over the table. */
class EnchantTableEntity: public TileEntity
{
public:
	EnchantTableEntity();
	bool shouldSave() { return true; }
	void tick();
	/// Now and a tick ago: time, how far open, which way
	float time, open, oOpen, rot, oRot;
};
#endif
