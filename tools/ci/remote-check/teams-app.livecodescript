script "RemoteCheckTeamsApp"
-- An application script of tools/ci/remote_check.py's own
-- (check_teams): teams, as an application offers them to its users,
-- and what a check needs to look at them from outside. Not part of the
-- kit.

function signUp pName, pPassword
   remoteUserAdd pName, pPassword
   if the result is not empty then remoteFail the result, remoteUserProblem(the result)
   return true
end signUp

function signIn pName, pPassword
   if not remoteUserSignIn(pName, pPassword) then
      remoteFail "sign_in_failed", "That name and password do not match."
   end if
   return remoteUser()
end signIn

-- as the library's own comments show it
function newTeam pLabel
   return remoteTeamMake(pLabel, remoteUser())
end newTeam

function myTeams
   return remoteUserTeams(remoteUser())
end myTeams

function teamInfo pTeam
   if not remoteTeamAllows(pTeam) then remoteFail "forbidden", "You are not in that team."
   return remoteTeamInfo(pTeam)
end teamInfo

function members pTeam
   if not remoteTeamAllows(pTeam) then remoteFail "forbidden", "You are not in that team."
   return remoteTeamMembers(pTeam)
end members

function addMember pTeam, pUser, pRole
   if not remoteTeamAllows(pTeam, "owner,admin") then remoteFail "forbidden", "Only its owners and admins add members."
   remoteTeamAdd pTeam, pUser, pRole
   return the result
end addMember

function setRole pTeam, pUser, pRole
   if not remoteTeamAllows(pTeam, "owner") then remoteFail "forbidden", "Only its owners give roles."
   remoteTeamSetRole pTeam, pUser, pRole
   return the result
end setRole

function removeMember pTeam, pUser
   if not remoteTeamAllows(pTeam, "owner,admin") then remoteFail "forbidden", "Only its owners and admins remove members."
   remoteTeamRemove pTeam, pUser
   return the result
end removeMember

function leaveTeam pTeam
   remoteTeamRemove pTeam, remoteUser()
   return the result
end leaveTeam

function renameTeam pTeam, pLabel
   if not remoteTeamAllows(pTeam, "owner") then remoteFail "forbidden", "Only its owners rename it."
   remoteTeamRename pTeam, pLabel
   return the result
end renameTeam

function deleteTeam pTeam
   if not remoteTeamAllows(pTeam, "owner") then remoteFail "forbidden", "Only its owners remove it."
   remoteTeamDelete pTeam
   return the result
end deleteTeam

function invite pTeam, pRole, pDays
   if not remoteTeamAllows(pTeam, "owner,admin") then remoteFail "forbidden", "Only its owners and admins invite."
   return remoteTeamInvite(pTeam, pRole, pDays)
end invite

function invites pTeam
   if not remoteTeamAllows(pTeam, "owner,admin") then remoteFail "forbidden", "Only its owners and admins see them."
   return remoteTeamInvites(pTeam)
end invites

function endInvite pTeam, pId
   if not remoteTeamAllows(pTeam, "owner,admin") then remoteFail "forbidden", "Only its owners and admins end them."
   remoteTeamInviteEnd pTeam, pId
   return the result
end endInvite

function join pCode
   local tTeam
   put remoteTeamJoin(pCode) into tTeam
   if tTeam is empty then remoteFail "bad_code", "That invitation is wrong, used or too old."
   return tTeam
end join

function putNote pTeam, pKey, pText
   if not remoteTeamAllows(pTeam) then remoteFail "forbidden", "You are not in that team."
   remoteStorePut remoteTeamStore("notes", pTeam), pKey, pText
   return true
end putNote

function notes pTeam
   if not remoteTeamAllows(pTeam) then remoteFail "forbidden", "You are not in that team."
   return remoteStoreAll(remoteTeamStore("notes", pTeam))
end notes

-- for a check: what an admin or a script on the server would do
function roleOf pTeam, pName
   return remoteTeamRole(pTeam, pName)
end roleOf

function teamsOf pName
   return remoteUserTeams(pName)
end teamsOf

function removeUser pName
   remoteUserRemove pName
   return the result
end removeUser

function makeFor pLabel, pName
   return remoteTeamMake(pLabel, pName)
end makeFor
