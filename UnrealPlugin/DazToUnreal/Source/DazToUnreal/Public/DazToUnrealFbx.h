#pragma once

#include "CoreMinimal.h"

// NOTE: This FBX include code was copied from FbxImporter.h
// Temporarily disable a few warnings due to virtual function abuse in FBX source files
#pragma warning( push )

#pragma warning( disable : 4263 ) // 'function' : member function does not override any base class virtual member function
#pragma warning( disable : 4264 ) // 'virtual_function' : no override available for virtual member function from base 'class'; function is hidden

// Include the fbx sdk header
// temp undef/redef of _O_RDONLY because kfbxcache.h (included by fbxsdk.h) does
// a weird use of these identifiers inside an enum.
#ifdef _O_RDONLY
#define TMP_UNFBX_BACKUP_O_RDONLY _O_RDONLY
#define TMP_UNFBX_BACKUP_O_WRONLY _O_WRONLY
#undef _O_RDONLY
#undef _O_WRONLY
#endif

//Robert G. : Packing was only set for the 64bits platform, but we also need it for 32bits.
//This was found while trying to trace a loop that iterate through all character links.
//The memory didn't match what the debugger displayed, obviously since the packing was not right.
#pragma pack(push,8)

#if PLATFORM_WINDOWS
// _CRT_SECURE_NO_DEPRECATE is defined but is not enough to suppress the deprecation
// warning for vsprintf and stricmp in VS2010.  Since FBX is able to properly handle the non-deprecated
// versions on the appropriate platforms, _CRT_SECURE_NO_DEPRECATE is temporarily undefined before
// including the FBX headers

// The following is a hack to make the FBX header files compile correctly under Visual Studio 2012 and Visual Studio 2013
#if _MSC_VER >= 1700
#define FBX_DLL_MSC_VER 1600
#endif


#endif // PLATFORM_WINDOWS

// FBX casts null pointer to a reference
THIRD_PARTY_INCLUDES_START
#include <fbxsdk.h>
THIRD_PARTY_INCLUDES_END

#pragma pack(pop)

#ifdef TMP_UNFBX_BACKUP_O_RDONLY
#define _O_RDONLY TMP_FBX_BACKUP_O_RDONLY
#define _O_WRONLY TMP_FBX_BACKUP_O_WRONLY
#undef TMP_UNFBX_BACKUP_O_RDONLY
#undef TMP_UNFBX_BACKUP_O_WRONLY
#endif

#pragma warning( pop )
// end of fbx include

class USkeleton;

class FDazToUnrealFbx
{
public:
	static void RenameDuplicateBones(FbxNode* RootNode);
	static void FixClusterTranformLinks(FbxScene* Scene, FbxNode* RootNode);
	static void RemoveBindPoses(FbxScene* Scene);
	static void AddWeightsToAllNodes(FbxNode* Parent);
	static FString GetObjectNameForMaterial(FbxSurfaceMaterial* Material);
	static void ParentAdditionalSkeletalMeshes(FbxScene* Scene);
	static void RemoveNodeAndReparent(FbxNode* NodeToRemove);
	static void FixTwistBones(FbxNode* RootNode);
	static void ConvertToEpicSkeleton(FbxScene* Scene);

	/** Collapses every skeleton node whose name is not present in TargetSkeleton into its nearest
	    surviving ancestor, moving that bone's skin weights with it and rigid-binding any prop geometry
	    parented to it (as CollapseRigidPropBones does). Prevents Daz prop bones (buttons, knots, ties)
	    accumulating on a shared UE skeleton. No-op without a target. */
	static void CollapseBonesNotInTargetSkeleton(FbxScene* Scene, FbxNode* RootNode, const USkeleton* TargetSkeleton, const TArray<FName>& BonesToPreserve);

	/** Collapses rigid Daz prop bones (buttons, knots, ties) into their nearest surviving parent.
	    Needs no target skeleton and does no name matching - see the comment block in the .cpp for
	    why that is the only thing that can work on an Epic Skeleton / MetaHuman import. */
	static void CollapseRigidPropBones(FbxScene* Scene, FbxNode* RootNode, const TArray<FName>& BonesToPreserve);
private:
	/** Applies the same transform the FBX importer will: FSkeletalMeshImportData::FixupBoneName(). */
	static FString FixupBoneNameForCompare(const FbxNode* Node);
	static void GatherBonesToCollapse(FbxNode* Node, const struct FReferenceSkeleton& TargetRef, const TSet<FString>& PreserveSet, TArray<FbxNode*>& OutNodes);
	/** True for a skeleton node (an FBX bone). */
	static bool IsBone(const FbxNode* Node);
	/** True for a cluster that actually deforms something (has control points). The one definition of "real weight". */
	static bool HasWeights(const FbxCluster* Cluster);
	/** True when any skin on Mesh has a cluster with real weights. */
	static bool MeshHasWeightedCluster(FbxMesh* Mesh);
	/** Calls Visit for every skin deformer on every mesh in Scene. Visit returns false to stop the walk;
	    then ForEachSkin returns false too. */
	static bool ForEachSkin(FbxScene* Scene, TFunctionRef<bool(FbxSkin*)> Visit);
	/** Node's global transform, re-evaluated rather than read from the evaluator's cache, so a read after a
	    re-parent or an Lcl change sees that change. */
	static FbxAMatrix FreshGlobal(FbxNode* Node);
	/** Sets Node's Lcl T/R/S so its global transform becomes Global under its CURRENT parent, then re-reads it
	    and warns if it moved OR turned (pivots, offsets and Pre/PostRotation are not representable in T/R/S). */
	static void SetLocalFromGlobal(FbxNode* Node, const FbxAMatrix& Global);
	static TSet<FString> MakePreserveSet(const TArray<FName>& BonesToPreserve);
	/** Warns and returns true when collapsing Num of Total bones (> 25%) looks like a detection failure. Why ends the warning. */
	static bool RefuseLargeCollapse(int32 Num, int32 Total, const FString& Why);
	static void TransferClusterWeights(FbxScene* Scene, FbxNode* From, FbxNode* To);
	static void FoldBonesIntoSurvivingParents(FbxScene* Scene, const TArray<FbxNode*>& ToCollapse);
	static FbxNode* FindSurvivingAncestor(FbxNode* Node, const TArray<FbxNode*>& ToCollapse);
	static void RigidBindPropGeometry(FbxScene* Scene, const TArray<FbxNode*>& ToCollapse);
	static FbxAMatrix BindLinkMatrixForBone(FbxScene* Scene, FbxNode* Bone);
	static void GatherSkinnedBones(FbxScene* Scene, TSet<FbxNode*>& OutSkinnedBones);
	static bool SubtreeHasMesh(FbxNode* Node);
	static bool SubtreeIsCollapsibleProp(FbxNode* Node, const TSet<FbxNode*>& SkinnedBones, const TSet<FString>& PreserveSet);
	static void GatherRigidPropBones(FbxNode* Node, const TSet<FbxNode*>& SkinnedBones, const TSet<FString>& PreserveSet, TArray<FbxNode*>& OutNodes);
	static void AppendSubtreeBones(FbxNode* Node, TArray<FbxNode*>& OutNodes);
	static int32 CountBones(FbxNode* Node);
	static void RenameDuplicateBones(FbxNode* RootNode, TMap<FString, int>& ExistingBones);
};