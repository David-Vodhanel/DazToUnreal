#include "DazToUnrealFbx.h"
#include "DazToUnreal.h"
#include "Animation/Skeleton.h"
#include "ReferenceSkeleton.h"
#include "Rendering/SkeletalMeshLODImporterData.h"



void FDazToUnrealFbx::RenameDuplicateBones(FbxNode* RootNode)
{
	TMap<FString, int> ExistingBones;
	RenameDuplicateBones(RootNode, ExistingBones);
}

void FDazToUnrealFbx::RenameDuplicateBones(FbxNode* RootNode, TMap<FString, int>& ExistingBones)
{
	if (RootNode == nullptr) return;

	if (IsBone(RootNode))
	{
		FString BoneName = UTF8_TO_TCHAR(RootNode->GetName());
		if (ExistingBones.Contains(BoneName))
		{
			ExistingBones[BoneName] += 1;
			BoneName = FString::Printf(TEXT("%s_RENAMED_%d"), *BoneName, ExistingBones[BoneName]);
			RootNode->SetName(TCHAR_TO_UTF8(*BoneName));
		}
		else
		{
			ExistingBones.Add(BoneName, 1);
		}
	}

	for (int ChildIndex = 0; ChildIndex < RootNode->GetChildCount(); ++ChildIndex)
	{
		FbxNode * ChildNode = RootNode->GetChild(ChildIndex);
		RenameDuplicateBones(ChildNode, ExistingBones);
	}
}

void FDazToUnrealFbx::FixClusterTranformLinks(FbxScene* Scene, FbxNode* RootNode)
{
	FbxGeometry* NodeGeometry = static_cast<FbxGeometry*>(RootNode->GetMesh());

	// Create missing weights
	if (NodeGeometry)
	{

		for (int DeformerIndex = 0; DeformerIndex < NodeGeometry->GetDeformerCount(); ++DeformerIndex)
		{
			FbxSkin* Skin = static_cast<FbxSkin*>(NodeGeometry->GetDeformer(DeformerIndex));
			if (Skin)
			{
				for (int ClusterIndex = 0; ClusterIndex < Skin->GetClusterCount(); ++ClusterIndex)
				{
					// Get the current tranform
					FbxAMatrix Matrix;
					FbxCluster* Cluster = Skin->GetCluster(ClusterIndex);
					Cluster->GetTransformLinkMatrix(Matrix);

					// Update the rotation
					FbxDouble3 Rotation = Cluster->GetLink()->PostRotation.Get();
					Matrix.SetR(Rotation);
					Cluster->SetTransformLinkMatrix(Matrix);
				}
			}
		}
	}

	for (int ChildIndex = 0; ChildIndex < RootNode->GetChildCount(); ++ChildIndex)
	{
		FbxNode* ChildNode = RootNode->GetChild(ChildIndex);
		FixClusterTranformLinks(Scene, ChildNode);
	}
}
void FDazToUnrealFbx::RemoveBindPoses(FbxScene* Scene)
{
	for (int32 PoseIndex = Scene->GetPoseCount() - 1; PoseIndex >= 0; --PoseIndex)
	{
		Scene->RemovePose(PoseIndex);
	}
}

void FDazToUnrealFbx::AddWeightsToAllNodes(FbxNode* Parent)
{
	//for (int ChildIndex = Parent->GetChildCount() - 1; ChildIndex >= 0; --ChildIndex)
	{
		FbxNode* ChildNode = Parent;//Parent->GetChild(ChildIndex);
		//RootBone->AddChild(ChildNode);
		FString ChildName = UTF8_TO_TCHAR(ChildNode->GetName());
		UE_LOG(LogTemp, Warning, TEXT("ChildNode %s Checking Weights"), *ChildName);

		if (FbxGeometry* NodeGeometry = static_cast<FbxGeometry*>(ChildNode->GetMesh()))
		{
			UE_LOG(LogTemp, Warning, TEXT("  No Deformers: %s"), *ChildName);
			if (NodeGeometry->GetDeformerCount() == 0)
			{
				FbxCluster* Cluster = FbxCluster::Create(Parent->GetScene(), "");
				Cluster->SetLink(Parent);
				Cluster->SetLinkMode(FbxCluster::eTotalOne);

				FbxSkin* Skin = FbxSkin::Create(Parent->GetScene(), "");
				Skin->AddCluster(Cluster);
				NodeGeometry->AddDeformer(Skin);

				for (int PolygonIndex = 0; PolygonIndex < ChildNode->GetMesh()->GetPolygonCount(); ++PolygonIndex)
				{
					for (int VertexIndex = 0; VertexIndex < ChildNode->GetMesh()->GetPolygonSize(PolygonIndex); ++VertexIndex)
					{
						int Vertex = ChildNode->GetMesh()->GetPolygonVertex(PolygonIndex, VertexIndex);
						Cluster->AddControlPointIndex(Vertex, 1.0f);
					}
				}
			}
		}

		//AddWeightsToAllNodes(ChildNode);
	}


}

FString FDazToUnrealFbx::GetObjectNameForMaterial(FbxSurfaceMaterial* Material)
{
	FbxScene* Scene = Material->GetScene();

	for (int32 MeshIndex = Scene->GetGeometryCount() - 1; MeshIndex >= 0; --MeshIndex)
	{
		FbxGeometry* Geometry = Scene->GetGeometry(MeshIndex);
		FbxNode* GeometryNode = Geometry->GetNode();
		int32 MaterialCount = GeometryNode->GetMaterialCount();
		for (int32 MaterialIndex = 0; MaterialIndex < MaterialCount; MaterialIndex++)
		{
			FbxSurfaceMaterial* NodeMaterial = GeometryNode->GetMaterial(MaterialIndex);
			if (NodeMaterial == Material)
			{
				FString ObjectName = UTF8_TO_TCHAR(Geometry->GetName());
				return ObjectName;
			}
		}
	}

	return FString();
}

// Some accesories attached in ways like using the DzRigidFollowNode become additional meshes.
// This function attached them to the skeleton of the primary mesh so the don't break the skeleton.
void FDazToUnrealFbx::ParentAdditionalSkeletalMeshes(FbxScene* Scene)
{
	FbxNode* RootNode = Scene->GetRootNode();

	// Find the root bone.  There should only be one bone off the scene root
	FbxNode* RootBone = nullptr;
	FString RootBoneName = TEXT("");
	for (int RootNodeIndex = Scene->GetNodeCount() -1; RootNodeIndex >= 0; --RootNodeIndex)
	{
		FbxNode* OtherRootNode = Scene->GetNode(RootNodeIndex);

		if (OtherRootNode != RootNode)
		{
			if (FbxSkeleton* OtherRootNodeSkeleton = OtherRootNode->GetSkeleton())
			{
				OtherRootNodeSkeleton->SetSkeletonType(FbxSkeleton::eLimbNode);
			}
			else if(OtherRootNode->GetMesh() == nullptr)
			{
				FbxSkeleton* SkeletonAttribute = FbxSkeleton::Create(Scene, OtherRootNode->GetName());
				SkeletonAttribute->SetSkeletonType(FbxSkeleton::eLimbNode);
				OtherRootNode->SetNodeAttribute(SkeletonAttribute);
			}
		}
	}
}


// Takes twist bones "out of line".  G3 and G8 have twist bones between some joints like thigh and knee.
void FDazToUnrealFbx::FixTwistBones(FbxNode* Node)
{
	if (Node == nullptr) return;

	// Process Children first since they'll get reparented
	for (int ChildIndex = Node->GetChildCount() - 1; ChildIndex >= 0; --ChildIndex)
	{
		FbxNode* ChildNode = Node->GetChild(ChildIndex);
		FixTwistBones(ChildNode);
	}

	if (IsBone(Node))
	{
		FString BoneName = UTF8_TO_TCHAR(Node->GetName());
		if (BoneName.Contains(TEXT("twist")))
		{
			for (int ChildIndex = Node->GetChildCount() - 1; ChildIndex >= 0; --ChildIndex)
			{
				FbxNode* ChildNode = Node->GetChild(ChildIndex);
				if (Node->GetParent())
				{
					Node->RemoveChild(ChildNode);
					Node->GetParent()->AddChild(ChildNode);
				}
			}
		}
	}
}

// Removes a node and re-parents it's children to it's current parent
void FDazToUnrealFbx::RemoveNodeAndReparent(FbxNode* NodeToRemove)
{
	if (FbxNode* ParentNode = NodeToRemove->GetParent())
	{
		for (int ChildIndex = NodeToRemove->GetChildCount() - 1; ChildIndex >= 0; --ChildIndex)
		{
			FbxNode* ChildNode = NodeToRemove->GetChild(ChildIndex);
			NodeToRemove->RemoveChild(ChildNode);
			ParentNode->AddChild(ChildNode);
		}
		ParentNode->RemoveChild(NodeToRemove);
	}
}

void FDazToUnrealFbx::ConvertToEpicSkeleton(FbxScene* Scene)
{
	TArray<FString> NodesToRemove;
	TMap<FString, FString> NodesToAdd;
	TMap<FString, FString> NodesToRename;

	NodesToRemove.Add(TEXT("pelvis"));

	// Add this under that
	NodesToAdd.Add(TEXT("spine_04"), TEXT("spine3"));

	NodesToRename.Add(TEXT("hip"), TEXT("pelvis"));




}

FString FDazToUnrealFbx::FixupBoneNameForCompare(const FbxNode* Node)
{
	// The FBX importer runs every node name through this before it becomes a bone (trim, then
	// spaces become hyphens). Comparing raw FBX names against a USkeleton would miss every Daz
	// bone containing a space, e.g. "AH CQO Knot 01" -> "AH-CQO-Knot-01".
	return FSkeletalMeshImportData::FixupBoneName(UTF8_TO_TCHAR(Node->GetName()));
}

bool FDazToUnrealFbx::IsBone(const FbxNode* Node)
{
	const FbxNodeAttribute* Attr = Node != nullptr ? Node->GetNodeAttribute() : nullptr;
	return Attr != nullptr && Attr->GetAttributeType() == FbxNodeAttribute::eSkeleton;
}

bool FDazToUnrealFbx::HasWeights(const FbxCluster* Cluster)
{
	// A cluster with no control points deforms nothing, so it does not make its link a skinned bone
	// or its mesh a skinned mesh. Daz exports these for bones it rigged but never actually weighted,
	// and counting them would hide real prop bones behind an empty cluster.
	return Cluster != nullptr && Cluster->GetControlPointIndicesCount() > 0;
}

bool FDazToUnrealFbx::MeshHasWeightedCluster(FbxMesh* Mesh)
{
	for (int SkinIndex = 0; SkinIndex < Mesh->GetDeformerCount(FbxDeformer::eSkin); ++SkinIndex)
	{
		const FbxSkin* Skin = static_cast<FbxSkin*>(Mesh->GetDeformer(SkinIndex, FbxDeformer::eSkin));
		for (int ClusterIndex = 0; Skin != nullptr && ClusterIndex < Skin->GetClusterCount(); ++ClusterIndex)
		{
			if (HasWeights(Skin->GetCluster(ClusterIndex)))
			{
				return true;
			}
		}
	}
	return false;
}

bool FDazToUnrealFbx::ForEachSkin(FbxScene* Scene, TFunctionRef<bool(FbxSkin*)> Visit)
{
	if (Scene == nullptr)
	{
		return true;
	}

	for (int NodeIndex = 0; NodeIndex < Scene->GetNodeCount(); ++NodeIndex)
	{
		FbxNode* MeshNode = Scene->GetNode(NodeIndex);
		FbxMesh* NodeMesh = MeshNode ? MeshNode->GetMesh() : nullptr;
		if (NodeMesh == nullptr)
		{
			continue;
		}

		for (int SkinIndex = 0; SkinIndex < NodeMesh->GetDeformerCount(FbxDeformer::eSkin); ++SkinIndex)
		{
			FbxSkin* Skin = static_cast<FbxSkin*>(NodeMesh->GetDeformer(SkinIndex, FbxDeformer::eSkin));
			if (Skin != nullptr && !Visit(Skin))
			{
				return false;
			}
		}
	}
	return true;
}

FbxAMatrix FDazToUnrealFbx::FreshGlobal(FbxNode* Node)
{
	// pForceEval: EvaluateGlobalTransform returns a reference into the evaluator's cache, and the FBX headers do not
	// say whether a re-parent or an Lcl*.Set invalidates it. Every read in the collapse passes follows such a change.
	return Node->EvaluateGlobalTransform(FBXSDK_TIME_INFINITE, FbxNode::eSourcePivot, false, true);
}

void FDazToUnrealFbx::SetLocalFromGlobal(FbxNode* Node, const FbxAMatrix& Global)
{
	FbxNode* Parent = Node->GetParent();
	const FbxAMatrix NewLocal = Parent != nullptr ? FreshGlobal(Parent).Inverse() * Global : Global;
	const FbxVector4 NewT = NewLocal.GetT();
	const FbxVector4 NewR = NewLocal.GetR();
	const FbxVector4 NewS = NewLocal.GetS();

	// FbxVector4 derives from FbxDouble4; these properties are FbxDouble3, so narrow explicitly.
	Node->LclTranslation.Set(FbxDouble3(NewT[0], NewT[1], NewT[2]));
	Node->LclRotation.Set(FbxDouble3(NewR[0], NewR[1], NewR[2]));
	Node->LclScaling.Set(FbxDouble3(NewS[0], NewS[1], NewS[2]));

	// Setting Lcl T/R/S only reproduces a global transform when the node's pivot state is neutral;
	// rotation/scaling pivots and offsets, and the node's own Pre/PostRotation, are folded into
	// EvaluateGlobalTransform() but not into T/R/S. Pivots and offsets mostly show up as a POSITION
	// error, but a node's own Pre/PostRotation changes only its ORIENTATION (translation is untouched
	// while the pivots are zero), so both are checked. Say so rather than shipping a misplaced node.
	const FbxAMatrix Actual = FreshGlobal(Node);
	const FbxVector4 MoveDelta = Actual.GetT() - Global.GetT();
	const double MoveError = FbxVector4(MoveDelta[0], MoveDelta[1], MoveDelta[2], 0.0).Length();
	// The angle between two unit quaternions is 2*acos(|q1.q2|); the abs covers q and -q being the same rotation.
	// GetQ() on a matrix with non-unit scale need not be unit length, which would read as a false turn: normalise copies.
	FbxQuaternion ActualQ = Actual.GetQ();
	FbxQuaternion GlobalQ = Global.GetQ();
	ActualQ.Normalize();
	GlobalQ.Normalize();
	const double Dot = FMath::Clamp(FMath::Abs(ActualQ.DotProduct(GlobalQ)), 0.0, 1.0);
	const double TurnDegrees = FMath::RadiansToDegrees(2.0 * FMath::Acos(Dot));
	if (MoveError > 0.01 || TurnDegrees > 0.1)
	{
		UE_LOG(LogDazToUnreal, Warning, TEXT("DazToUnreal: node [%s] moved %.3f units and turned %.2f degrees when reparented - its pivot / Pre/PostRotation state did not survive the T/R/S assignment."),
			UTF8_TO_TCHAR(Node->GetName()), MoveError, TurnDegrees);
	}
}

TSet<FString> FDazToUnrealFbx::MakePreserveSet(const TArray<FName>& BonesToPreserve)
{
	TSet<FString> PreserveSet;
	for (const FName& BoneName : BonesToPreserve)
	{
		PreserveSet.Add(BoneName.ToString());
	}
	return PreserveSet;
}

bool FDazToUnrealFbx::RefuseLargeCollapse(int32 Num, int32 Total, const FString& Why)
{
	// If a quarter of the skeleton is about to go, the detection is far more likely to be wrong than
	// the asset is. Bail loudly rather than gut the mesh.
	const float RemoveFraction = Total > 0 ? (float)Num / (float)Total : 0.0f;
	if (RemoveFraction <= 0.25f)
	{
		return false;
	}
	UE_LOG(LogDazToUnreal, Warning, TEXT("DazToUnreal: refusing to collapse %d of %d bones (%.0f%%) %s"),
		Num, Total, RemoveFraction * 100.0f, *Why);
	return true;
}

void FDazToUnrealFbx::GatherBonesToCollapse(FbxNode* Node, const FReferenceSkeleton& TargetRef, const TSet<FString>& PreserveSet, TArray<FbxNode*>& OutNodes)
{
	if (Node == nullptr)
	{
		return;
	}

	if (IsBone(Node))
	{
		const FString BoneName = FixupBoneNameForCompare(Node);

		// Never the root, never a bone the project asked to keep.
		if (Node->GetParent() != nullptr
			&& !PreserveSet.Contains(BoneName)
			&& TargetRef.FindRawBoneIndex(FName(*BoneName)) == INDEX_NONE)
		{
			OutNodes.Add(Node);
		}
	}

	for (int ChildIndex = 0; ChildIndex < Node->GetChildCount(); ++ChildIndex)
	{
		GatherBonesToCollapse(Node->GetChild(ChildIndex), TargetRef, PreserveSet, OutNodes);
	}
}

void FDazToUnrealFbx::TransferClusterWeights(FbxScene* Scene, FbxNode* From, FbxNode* To)
{
	if (Scene == nullptr || From == nullptr || To == nullptr)
	{
		return;
	}

	ForEachSkin(Scene, [Scene, From, To](FbxSkin* Skin)
	{
		FbxCluster* SourceCluster = nullptr;
		FbxCluster* DestCluster = nullptr;
		for (int ClusterIndex = 0; ClusterIndex < Skin->GetClusterCount(); ++ClusterIndex)
		{
			FbxCluster* Cluster = Skin->GetCluster(ClusterIndex);
			if (Cluster->GetLink() == From)
			{
				SourceCluster = Cluster;
			}
			else if (Cluster->GetLink() == To)
			{
				DestCluster = Cluster;
			}
		}

		if (SourceCluster == nullptr)
		{
			return true;
		}

		if (DestCluster == nullptr)
		{
			FbxAMatrix TransformMatrix;
			SourceCluster->GetTransformMatrix(TransformMatrix);

			DestCluster = FbxCluster::Create(Scene, "");
			DestCluster->SetLink(To);
			DestCluster->SetLinkMode(SourceCluster->GetLinkMode());
			DestCluster->SetTransformMatrix(TransformMatrix);
			DestCluster->SetTransformLinkMatrix(BindLinkMatrixForBone(Scene, To));
			Skin->AddCluster(DestCluster);
		}

		// Accumulate, so a control point already weighted to the target ends up with one
		// summed entry rather than two competing ones.
		TMap<int, double> MergedWeights;
		{
			const int* Indices = DestCluster->GetControlPointIndices();
			const double* Weights = DestCluster->GetControlPointWeights();
			for (int i = 0; i < DestCluster->GetControlPointIndicesCount(); ++i)
			{
				MergedWeights.FindOrAdd(Indices[i]) += Weights[i];
			}
		}
		{
			const int* Indices = SourceCluster->GetControlPointIndices();
			const double* Weights = SourceCluster->GetControlPointWeights();
			for (int i = 0; i < SourceCluster->GetControlPointIndicesCount(); ++i)
			{
				MergedWeights.FindOrAdd(Indices[i]) += Weights[i];
			}
		}

		DestCluster->SetControlPointIWCount(0);
		for (const TPair<int, double>& Pair : MergedWeights)
		{
			DestCluster->AddControlPointIndex(Pair.Key, Pair.Value);
		}

		Skin->RemoveCluster(SourceCluster);
		SourceCluster->Destroy();
		return true;
	});
}

void FDazToUnrealFbx::CollapseBonesNotInTargetSkeleton(FbxScene* Scene, FbxNode* RootNode, const USkeleton* TargetSkeleton, const TArray<FName>& BonesToPreserve)
{
	// No target skeleton means nothing to compare against. Never guess.
	if (Scene == nullptr || RootNode == nullptr || TargetSkeleton == nullptr)
	{
		return;
	}

	const FReferenceSkeleton& TargetRef = TargetSkeleton->GetReferenceSkeleton();
	if (TargetRef.GetRawBoneNum() == 0)
	{
		return;
	}

	TArray<FbxNode*> ToCollapse;
	GatherBonesToCollapse(RootNode, TargetRef, MakePreserveSet(BonesToPreserve), ToCollapse);

	if (ToCollapse.Num() == 0)
	{
		return;
	}

	const int32 TotalBones = CountBones(RootNode);
	if (RefuseLargeCollapse(ToCollapse.Num(), TotalBones, FString::Printf(TEXT("against skeleton [%s] - that looks like a name-matching failure, not prop bones."), *TargetSkeleton->GetName())))
	{
		return;
	}

	// Geometry rigid-parented to a collapsing bone would be moved onto the surviving bone by the fold,
	// and the importer mints a bone for a mesh parented to a bone (see RigidBindPropGeometry). So
	// bind it first, as the rigid pass does, while the bones it hangs off still exist.
	RigidBindPropGeometry(Scene, ToCollapse);

	// GatherBonesToCollapse walks pre-order, so a descendant always sits at a higher index than
	// its ancestor. Iterating backwards folds a chain of prop bones outward, child before parent.
	FoldBonesIntoSurvivingParents(Scene, ToCollapse);

	UE_LOG(LogDazToUnreal, Display, TEXT("DazToUnreal: collapsed %d of %d bone(s) absent from skeleton [%s]."),
		ToCollapse.Num(), TotalBones, *TargetSkeleton->GetName());
}

void FDazToUnrealFbx::FoldBonesIntoSurvivingParents(FbxScene* Scene, const TArray<FbxNode*>& ToCollapse)
{
	for (int32 Index = ToCollapse.Num() - 1; Index >= 0; --Index)
	{
		FbxNode* Node = ToCollapse[Index];

		// Fold into the nearest ancestor that is actually surviving.
		FbxNode* Target = FindSurvivingAncestor(Node, ToCollapse);
		if (Target == nullptr)
		{
			continue;
		}

		UE_LOG(LogDazToUnreal, Log, TEXT("DazToUnreal: collapsing bone [%s] into [%s]"),
			*FixupBoneNameForCompare(Node), UTF8_TO_TCHAR(Target->GetName()));

		TransferClusterWeights(Scene, Node, Target);

		// RemoveNodeAndReparent keeps each child's LOCAL transform, which would move any child we
		// keep. Capture world placement first, restore it after.
		TArray<TPair<FbxNode*, FbxAMatrix>> ChildGlobals;
		for (int ChildIndex = 0; ChildIndex < Node->GetChildCount(); ++ChildIndex)
		{
			FbxNode* ChildNode = Node->GetChild(ChildIndex);
			ChildGlobals.Emplace(ChildNode, FreshGlobal(ChildNode));
		}

		RemoveNodeAndReparent(Node);

		for (const TPair<FbxNode*, FbxAMatrix>& Pair : ChildGlobals)
		{
			SetLocalFromGlobal(Pair.Key, Pair.Value);
		}

		Node->Destroy();
	}
}

// ---------------------------------------------------------------------------------------------
// Rigid prop-bone collapse.
//
// WHY THIS EXISTS ALONGSIDE CollapseBonesNotInTargetSkeleton. That pass needs a target USkeleton
// to compare names against, and FDazToUnrealUtils::GetSkeletonForImport returns an EMPTY path
// whenever bCreateUniqueSkeleton is set - which ImportFromDaz forces on for every Epic Skeleton
// and MetaHuman import. So on exactly the imports that motivated the feature it can never run:
// TryLoad() yields null and the call site skips it, silently.
//
// Pointing that pass at the Epic skeleton instead does not rescue it. At this point in
// ImportFromDaz the FBX still carries Daz bone names - a Genesis 9 export has l_upperarm /
// spine1 / neck1 / l_shoulder - while an Epic skeleton is Epic-named. Nearly every bone would
// miss and the >25% guard would (correctly) refuse. ConvertToEpicSkeleton does not run until much
// later, on the imported USkeletalMesh, long after this FbxScene is gone.
//
// So this pass uses no names and no target skeleton at all. A Daz rigid prop - a button, knot or
// tie - is structurally distinct: nothing is skinned to its bone. The geometry rides the bone by
// rigid parenting, which is precisely why the loop in DazToUnreal.cpp logs "leaving prop geometry
// (...) attached to bone: ..." for these and for nothing else. A bone is therefore a prop bone
// when no FbxCluster in the scene links to it or to anything beneath it, and its subtree carries
// at least one mesh.
//
// The "nothing skinned anywhere beneath it" half is what makes the collapse safe: a bone nothing
// is weighted to cannot lose deformation by being removed. The "carries a mesh" half is what
// spares the IK bones ImportFromDaz injects just above (ik_foot_root, ik_hand_gun, ...) - nothing
// is skinned to those either, but they carry no geometry, so they are not props.
// ---------------------------------------------------------------------------------------------

void FDazToUnrealFbx::GatherSkinnedBones(FbxScene* Scene, TSet<FbxNode*>& OutSkinnedBones)
{
	ForEachSkin(Scene, [&OutSkinnedBones](FbxSkin* Skin)
	{
		for (int ClusterIndex = 0; ClusterIndex < Skin->GetClusterCount(); ++ClusterIndex)
		{
			FbxCluster* Cluster = Skin->GetCluster(ClusterIndex);
			if (HasWeights(Cluster) && Cluster->GetLink() != nullptr)
			{
				OutSkinnedBones.Add(Cluster->GetLink());
			}
		}
		return true;
	});
}

bool FDazToUnrealFbx::SubtreeHasMesh(FbxNode* Node)
{
	if (Node == nullptr)
	{
		return false;
	}
	if (Node->GetMesh() != nullptr)
	{
		return true;
	}
	for (int ChildIndex = 0; ChildIndex < Node->GetChildCount(); ++ChildIndex)
	{
		if (SubtreeHasMesh(Node->GetChild(ChildIndex)))
		{
			return true;
		}
	}
	return false;
}

bool FDazToUnrealFbx::SubtreeIsCollapsibleProp(FbxNode* Node, const TSet<FbxNode*>& SkinnedBones, const TSet<FString>& PreserveSet)
{
	if (Node == nullptr)
	{
		return true;
	}

	if (IsBone(Node))
	{
		// One skinned or preserved bone anywhere below disqualifies the whole subtree. Collapsing
		// an ancestor of a real bone would drag that bone up the hierarchy along with it.
		if (SkinnedBones.Contains(Node) || PreserveSet.Contains(FixupBoneNameForCompare(Node)))
		{
			return false;
		}
	}

	for (int ChildIndex = 0; ChildIndex < Node->GetChildCount(); ++ChildIndex)
	{
		if (!SubtreeIsCollapsibleProp(Node->GetChild(ChildIndex), SkinnedBones, PreserveSet))
		{
			return false;
		}
	}
	return true;
}

int32 FDazToUnrealFbx::CountBones(FbxNode* Node)
{
	if (Node == nullptr)
	{
		return 0;
	}

	int32 Count = IsBone(Node) ? 1 : 0;
	for (int ChildIndex = 0; ChildIndex < Node->GetChildCount(); ++ChildIndex)
	{
		Count += CountBones(Node->GetChild(ChildIndex));
	}
	return Count;
}

void FDazToUnrealFbx::AppendSubtreeBones(FbxNode* Node, TArray<FbxNode*>& OutNodes)
{
	if (Node == nullptr)
	{
		return;
	}

	if (IsBone(Node))
	{
		// Pre-order, so a descendant always lands at a higher index than its ancestor - which is
		// what lets FoldBonesIntoSurvivingParents iterate backwards and fold child before parent.
		OutNodes.Add(Node);
	}
	for (int ChildIndex = 0; ChildIndex < Node->GetChildCount(); ++ChildIndex)
	{
		AppendSubtreeBones(Node->GetChild(ChildIndex), OutNodes);
	}
}

void FDazToUnrealFbx::GatherRigidPropBones(FbxNode* Node, const TSet<FbxNode*>& SkinnedBones, const TSet<FString>& PreserveSet, TArray<FbxNode*>& OutNodes)
{
	if (Node == nullptr)
	{
		return;
	}

	const bool bIsBone = IsBone(Node);

	// Never the root. Take the OUTERMOST qualifying bone and everything under it, so a chain such
	// as Knot-02 -> AH-CQO-Knot-02 -> (prop mesh) folds in one piece rather than leaving the
	// intermediate bone behind - which is what the reported symptom actually looked like.
	if (bIsBone
		&& Node->GetParent() != nullptr
		&& SubtreeIsCollapsibleProp(Node, SkinnedBones, PreserveSet)
		&& SubtreeHasMesh(Node))
	{
		AppendSubtreeBones(Node, OutNodes);
		return;
	}

	for (int ChildIndex = 0; ChildIndex < Node->GetChildCount(); ++ChildIndex)
	{
		GatherRigidPropBones(Node->GetChild(ChildIndex), SkinnedBones, PreserveSet, OutNodes);
	}
}

void FDazToUnrealFbx::CollapseRigidPropBones(FbxScene* Scene, FbxNode* RootNode, const TArray<FName>& BonesToPreserve)
{
	if (Scene == nullptr || RootNode == nullptr)
	{
		return;
	}

	const TSet<FString> PreserveSet = MakePreserveSet(BonesToPreserve);

	TSet<FbxNode*> SkinnedBones;
	GatherSkinnedBones(Scene, SkinnedBones);

	// Nothing skinned at all would make every bone look like a prop. Refuse rather than flatten an
	// entire skeleton on the strength of a scene we evidently did not understand.
	if (SkinnedBones.Num() == 0)
	{
		UE_LOG(LogDazToUnreal, Warning, TEXT("DazToUnreal: prop-bone collapse found no skinned bones at all - refusing, this does not look like a skinned mesh."));
		return;
	}

	TArray<FbxNode*> ToCollapse;
	GatherRigidPropBones(RootNode, SkinnedBones, PreserveSet, ToCollapse);

	const int32 TotalBones = CountBones(RootNode);

	// Every exit from here on says what it decided, so "nothing happened" is distinguishable from "never ran".
	if (ToCollapse.Num() == 0)
	{
		UE_LOG(LogDazToUnreal, Display, TEXT("DazToUnreal: prop-bone collapse found no rigid prop bones among %d bone(s) - nothing to do."), TotalBones);
		return;
	}

	if (RefuseLargeCollapse(ToCollapse.Num(), TotalBones, TEXT("as rigid props - that looks like a detection failure, not prop bones.")))
	{
		return;
	}

	// Order matters: the geometry must be re-bound while the bones it hangs off still exist.
	RigidBindPropGeometry(Scene, ToCollapse);
	FoldBonesIntoSurvivingParents(Scene, ToCollapse);

	UE_LOG(LogDazToUnreal, Display, TEXT("DazToUnreal: collapsed %d rigid prop bone(s) of %d into their nearest surviving parents."),
		ToCollapse.Num(), TotalBones);
}

FbxNode* FDazToUnrealFbx::FindSurvivingAncestor(FbxNode* Node, const TArray<FbxNode*>& ToCollapse)
{
	FbxNode* Target = Node != nullptr ? Node->GetParent() : nullptr;
	while (Target != nullptr && ToCollapse.Contains(Target))
	{
		Target = Target->GetParent();
	}
	return Target;
}

// Rigidly binds the prop geometry hanging off collapsing bones to the bone that will survive, then
// moves it off the skeleton to the scene root.
//
// WHY THIS IS NEEDED ON TOP OF REMOVING THE BONES. Removing the prop bones is not sufficient on its
// own: the FBX importer mints a bone for ANY mesh node parented to a bone, so the geometry node
// simply becomes the bone that was just deleted, and the skeleton still gains a bone.
//
// Skinning the geometry instead puts it on the same footing as every other skinned mesh in the
// scene, which DazToUnreal.cpp already moves to the scene root. One cluster, every control point at
// weight 1.0, linked to the surviving ancestor - so the prop moves exactly as it did when it was
// rigid-parented, and contributes no bone of its own.
//
// A mesh that already carries real skin weights (a strap parented under a buckle bone but skinned to
// the arm) is NOT rigid-bound: a full-weight cluster would halve its existing weights after
// normalisation. It is only moved to the scene root, like every other skinned mesh.
void FDazToUnrealFbx::RigidBindPropGeometry(FbxScene* Scene, const TArray<FbxNode*>& ToCollapse)
{
	if (Scene == nullptr)
	{
		return;
	}

	FbxNode* SceneRoot = Scene->GetRootNode();
	if (SceneRoot == nullptr)
	{
		return;
	}

	// Collect before mutating: reparenting inside a GetChild() walk skips entries.
	TArray<TPair<FbxNode*, FbxNode*>> MeshAndTarget;
	for (FbxNode* Bone : ToCollapse)
	{
		FbxNode* Target = FindSurvivingAncestor(Bone, ToCollapse);
		if (Target == nullptr)
		{
			continue;
		}

		for (int ChildIndex = 0; ChildIndex < Bone->GetChildCount(); ++ChildIndex)
		{
			FbxNode* ChildNode = Bone->GetChild(ChildIndex);
			if (ChildNode != nullptr && ChildNode->GetMesh() != nullptr)
			{
				MeshAndTarget.Emplace(ChildNode, Target);
			}
		}
	}

	for (const TPair<FbxNode*, FbxNode*>& Pair : MeshAndTarget)
	{
		FbxNode* MeshNode = Pair.Key;
		FbxNode* Target = Pair.Value;
		FbxMesh* Mesh = MeshNode->GetMesh();

		// Bind pose is the placement the geometry has right now, before it is moved.
		const FbxAMatrix MeshGlobal = FreshGlobal(MeshNode);

		const bool bAlreadySkinned = MeshHasWeightedCluster(Mesh);

		if (!bAlreadySkinned)
		{
			FbxSkin* Skin = Mesh->GetDeformerCount(FbxDeformer::eSkin) > 0
				? static_cast<FbxSkin*>(Mesh->GetDeformer(0, FbxDeformer::eSkin))
				: nullptr;
			if (Skin == nullptr)
			{
				Skin = FbxSkin::Create(Scene, "");
				Mesh->AddDeformer(Skin);
			}

			FbxCluster* Cluster = FbxCluster::Create(Scene, "");
			Cluster->SetLink(Target);
			Cluster->SetLinkMode(FbxCluster::eTotalOne);
			Cluster->SetTransformMatrix(MeshGlobal);
			Cluster->SetTransformLinkMatrix(BindLinkMatrixForBone(Scene, Target));
			for (int PointIndex = 0; PointIndex < Mesh->GetControlPointsCount(); ++PointIndex)
			{
				Cluster->AddControlPointIndex(PointIndex, 1.0);
			}
			Skin->AddCluster(Cluster);
		}

		// Skinned either way now: take it off the skeleton entirely - the same destination
		// DazToUnreal.cpp gives every other skinned mesh - and restore its world placement.
		if (FbxNode* OldParent = MeshNode->GetParent())
		{
			OldParent->RemoveChild(MeshNode);
		}
		SceneRoot->AddChild(MeshNode);
		SetLocalFromGlobal(MeshNode, MeshGlobal);

		if (bAlreadySkinned)
		{
			UE_LOG(LogDazToUnreal, Log, TEXT("DazToUnreal: prop geometry [%s] is already skinned - moved to the scene root, not rigid-bound to [%s]"),
				UTF8_TO_TCHAR(MeshNode->GetName()), UTF8_TO_TCHAR(Target->GetName()));
		}
		else
		{
			UE_LOG(LogDazToUnreal, Log, TEXT("DazToUnreal: rigid-bound prop geometry [%s] to bone [%s]"),
				UTF8_TO_TCHAR(MeshNode->GetName()), UTF8_TO_TCHAR(Target->GetName()));
		}
	}
}

// Returns the bind matrix to use when linking a NEW cluster to Bone.
//
// It must match what the FBX importer will actually use as that bone's bind pose, and that is NOT
// Bone->EvaluateGlobalTransform(). Two things conspire:
//
//  1. FixClusterTranformLinks (called from ImportFromDaz long before this pass) rewrites EVERY
//     authored cluster's TransformLinkMatrix rotation to the LINK'S PostRotation. So by the time we
//     get here, every cluster in the scene is in that convention and a freshly evaluated global
//     transform is not.
//  2. UE takes a bone's bind pose from the FIRST cluster it finds linking that bone
//     (FbxSkeletalMeshImport.cpp, RecursiveBuildSkeleton / GlobalsPerLink). Bind poses have already
//     been stripped by RemoveBindPoses, so there is no FbxPose to override it.
//
// A cluster built in a different frame from the one UE adopts places its geometry at
// AdoptedBind^-1 * OurBind away from where it belongs - a fixed offset, which is exactly how this
// first showed up: the knots imported into empty space beside the dress.
//
// So: copy the matrix from an existing cluster on the same bone whenever there is one, and only
// synthesise it - in the same convention FixClusterTranformLinks imposes - when there is not.
FbxAMatrix FDazToUnrealFbx::BindLinkMatrixForBone(FbxScene* Scene, FbxNode* Bone)
{
	FbxAMatrix Matrix;
	if (Bone == nullptr)
	{
		return Matrix;
	}

	const bool bWalkedAll = ForEachSkin(Scene, [Bone, &Matrix](FbxSkin* Skin)
	{
		for (int ClusterIndex = 0; ClusterIndex < Skin->GetClusterCount(); ++ClusterIndex)
		{
			FbxCluster* Cluster = Skin->GetCluster(ClusterIndex);
			if (Cluster != nullptr && Cluster->GetLink() == Bone)
			{
				Cluster->GetTransformLinkMatrix(Matrix);
				return false;
			}
		}
		return true;
	});
	if (!bWalkedAll)
	{
		return Matrix;
	}

	// No existing cluster on this bone. Build the same thing FixClusterTranformLinks would have
	// left behind: the global transform with its rotation replaced by the bone's PostRotation.
	Matrix = FreshGlobal(Bone);
	Matrix.SetR(Bone->PostRotation.Get());
	return Matrix;
}
