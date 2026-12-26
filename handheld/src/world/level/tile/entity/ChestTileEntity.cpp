#include "ChestTileEntity.h"
#include "../ChestTile.h"
#include "../../Level.h"
#include "../../../Facing.h"
#include "../../../entity/player/Player.h"
#include "../../../../nbt/NbtIo.h"

ChestTileEntity::ChestTileEntity()
:	super(TileEntityType::Chest),
	FillingContainer(ItemsSize, 0, ContainerType::CONTAINER, false),
	tickInterval(0),
	openCount(0),
	openness(0), oOpenness(0),
	title("Chest"), shown(27), carried(false), lidX(0), lidY(-1), lidZ(0)
{
	rendererId = TR_CHEST_RENDERER;
}

int ChestTileEntity::getContainerSize() const
{
	return ItemsSize;
}

ItemInstance* ChestTileEntity::getItem( int slot )
{
	return items[slot];
}

/*
ItemInstance ChestTileEntity::removeItem( int slot, int count )
{
	if (!items[slot].isNull()) {
		if (items[slot].count <= count) {
			ItemInstance item = items[slot];
			items[slot].setNull();
			this->setChanged();
			return item;
		} else {
			ItemInstance i = items[slot].remove(count);
			if (items[slot].count == 0) items[slot].setNull();
			this->setChanged();
			return i;
		}
	}
	return ItemInstance();
}

ItemInstance ChestTileEntity::removeItemNoUpdate( int slot )
{
	if (!items[slot].isNull()) {
		ItemInstance item = items[slot];
		items[slot].setNull();
		return item;
	}
	return ItemInstance();
}

void ChestTileEntity::setItem( int slot, ItemInstance* item )
{
	items[slot] = item? *item : ItemInstance();
	if (item != NULL && item->count > getMaxStackSize()) item->count = getMaxStackSize();
	this->setChanged();
}
*/

std::string ChestTileEntity::getName() const
{
	return "container.chest";
}

bool ChestTileEntity::shouldSave() {
	for (int i = 0; i < ItemsSize; ++i)
		if (items[i] && !items[i]->isNull()) return true;
	return false;
}

void ChestTileEntity::load( CompoundTag* base )
{
	super::load(base);

	if (!base->contains("Items"))//, Tag::TAG_List)
		return;

	ListTag* inventoryList = base->getList("Items");
	for (int i = 0; i < inventoryList->size(); i++) {
		Tag* ttag = inventoryList->get(i);
		if (ttag->getId() != Tag::TAG_Compound)
			continue;

		CompoundTag* tag = (CompoundTag*) ttag;
		int slot = tag->getByte("Slot") & 0xff;
		if (slot >= 0 && slot < ItemsSize) {
			if (!items[slot]) items[slot] = new ItemInstance(); //@chestodo
			items[slot]->load(tag);
		}
	}
}

bool ChestTileEntity::save( CompoundTag* base )
{
	if (!super::save(base))
		return false;

	ListTag* listTag = new ListTag();

	for (int i = 0; i < ItemsSize; i++) {
		if (items[i] && !items[i]->isNull()) {
			CompoundTag* tag = new CompoundTag();
			tag->putByte("Slot", (char) i);
			items[i]->save(tag);
			listTag->add(tag);
		}
	}
	base->put("Items", listTag);
	return true;
}

int ChestTileEntity::getMaxStackSize() const
{
	return Container::LARGE_MAX_STACK_SIZE;
}

bool ChestTileEntity::stillValid( Player* player )
{
	if (carried) return true;
	if (level->getTileEntity(x, y, z) != this) return false;
	if (player->distanceToSqr(x + 0.5f, y + 0.5f, z + 0.5f) > 8 * 8) return false;
	return true;
}

bool ChestTileEntity::push(ItemInstance& item, int first, int last) {
	if (last < 0) last = shown;
	const int before = item.count;
	for (int pass = 0; pass < 2; ++pass) // onto stacks first, then into empty slots
		for (int i = first; i < last && item.count > 0; ++i) {
			ItemInstance* there = getItem(i);
			if (!there || there->isNull()) {
				if (pass) { ItemInstance copy(item); setItem(i, &copy); item.count = 0; }
			} else if (!pass && ItemInstance::isStackable(there, &item)) {
				const int n = Mth::Min(item.count, there->getMaxStackSize() - there->count);
				if (n > 0) { there->count += n; item.count -= n; }
			}
		}
	if (item.count != before && level) setChanged();
	return item.count != before;
}

ChestTileEntity* ChestTileEntity::other() const
{
	if (carried || !level || type != TileEntityType::Chest) return NULL;
	const int f = ChestTile::partner(level, x, y, z);
	if (f < 0) return NULL;
	TileEntity* te = level->getTileEntity(x + Facing::STEP_X[f], y, z + Facing::STEP_Z[f]);
	return TileEntity::isType(te, TileEntityType::Chest) ? (ChestTileEntity*)te : NULL;
}

bool ChestTileEntity::isFirst() const
{
	const int f = level ? ChestTile::partner(level, x, y, z) : -1;
	return f != Facing::NORTH && f != Facing::WEST;
}

void ChestTileEntity::tick()
{
	super::tick();

	if (++tickInterval >= 4 * SharedConstants::TicksPerSecond) {
		level->tileEvent(x, y, z, ChestTile::EVENT_SET_OPEN_COUNT, openCount);
		tickInterval = 0;
	}

	oOpenness = openness;
	if (openCount > 0 ? openness >= 1 : openness <= 0) return;

	const float was = openness;
	openness = Mth::clamp(openness + (openCount > 0 ? 0.1f : -0.1f), 0.0f, 1.0f);
	const bool opens = openCount > 0 && was == 0, closes = openness < 0.5f && was >= 0.5f;
	if ((opens || closes) && isFirst()) {
		const ChestTileEntity* half = other(); // one sound, from the middle
		const float xc = half ? (x + half->x) * 0.5f : x, zc = half ? (z + half->z) * 0.5f : z;
		level->playSound(xc + 0.5f, y + 0.5f, zc + 0.5f, opens ? "random.chestopen" : "random.chestclosed", 0.5f, level->random.nextFloat() * 0.1f + 0.9f);
	}
}

void ChestTileEntity::triggerEvent( int b0, int b1 )
{
	if (b0 == ChestTile::EVENT_SET_OPEN_COUNT) {
		openCount = b1;
	}
}

void ChestTileEntity::startOpen()
{
	openCount++;
	level->tileEvent(x, y, z, ChestTile::EVENT_SET_OPEN_COUNT, openCount);
}

void ChestTileEntity::stopOpen()
{
	openCount--;
	level->tileEvent(x, y, z, ChestTile::EVENT_SET_OPEN_COUNT, openCount);
}
